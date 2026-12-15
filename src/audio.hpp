/* == AUDIO.HPP ============================================================ **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This the file handles audio management of sources and streams       ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace IAudio {                     // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace IClock::P;             using namespace ICVarDef::P;
using namespace IDuration::P;          using namespace IError::P;
using namespace IEvtMain::P;           using namespace IGCHelper::P;
using namespace IHelper::P;            using namespace ILog::P;
using namespace ILuaFunc::P;           using namespace IMixer::P;
using namespace IOal::P;               using namespace ISample::P;
using namespace ISource::P;            using namespace IStd::P;
using namespace IStream::P;            using namespace IString::P;
using namespace ISysUtil::P;           using namespace IThread::P;
using namespace IVideo::P;             using namespace LOal::Types;
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* -- Class prototype and global ------------------------------------------- */
class Audio;                           // Class prototype
static Audio *cAudio = nullptr;        // Pointer to global class
/* -- Class body ----------------------------------------------------------- */
class Audio :                          // Members initially private
  /* -- Base classes ------------------------------------------------------- */
  GCHelper<Audio>,                     // Global pointer helper
  InitHelper,                          // Initialisation helper class
  EvtMainRegAuto                       // Frequently used events
{ /* -- Monitoring thread timers ------------------------------------------- */
  Thread           tThread;            // Audio thread class
  ClkTimePoint     ctpNextCheck;       // Next check for hardware changes
  AtomicClkDuration acdCheckRate,      // Check rate
                   acdThreadDelay;     // Thread sleep time
  const ClkDuration cdDiscWait;        // Sleep time waiting for main thread
  const CbThFunc   ctfThSysEvts,       // Thread function to use
                   ctfThNoSysEvts;     // Thread function to use
  size_t           stDevice;           // User chosen device
  /* -- Devices ------------------------------------------------------------ */
  StdReserved<StrVector> svPBDevices,  // List of playback devices
                         svCTDevices;  // List of capture devices
  /* -- References --------------------------------------------------------- */
  LuaFunc          lfOnUpdate;         // Fire this when device updates
  /* -- Playback device list was updated ----------------------------------- */
  void AudioOnPbkDeviceUpdated(const EvtMainEvent&) { return AudioDoReInit(); }
  /* -- Capture device list was updated ------------------------------------ */
  void AudioOnCapDeviceUpdated(const EvtMainEvent&)
  { // Clear and re-enumerate capture devices
    AudioGetCapDevices().clear();
    AudioEnumCaptureDevices();
    // Send Lua event with isplaybackdevice set to false
    lfOnUpdate.LuaFuncDispatch(false);
  }
  /* -- Init thread -------------------------------------------------------- */
  void AudioInitThread()
  { // Log that the thread is starting
    cLog->LogDebugSafe("Audio monitoring thread initialising...");
    // Reset the check time and start the minimal thread
    AudioResetCheckTime();
    tThread.ThreadInit(cOal->FlagIsSet(AFL_HAVESEPBDDC) ?
      ctfThSysEvts : ctfThNoSysEvts, this);
    // Log completion of thread startup
    cLog->LogDebugExSafe("Audio monitoring thread initialised (D:$;C:$)!",
      durShort.Parse(ClockDurationToDouble(acdThreadDelay)),
      durShort.Parse(ClockDurationToDouble(acdCheckRate)));
  }
  /* -- DeInit thread ------------------------------------------------------ */
  void AudioDeInitThread()
  { // Stop and deinit the thread and log progress
    cLog->LogDebugSafe("Audio monitoring thread deinitialising...");
    tThread.ThreadDeInit();
    ctpNextCheck = ctpMax;
    cLog->LogDebugSafe("Audio monitoring thread deinitialised.");
  }
  /* -- Reset timer interval ----------------------------------------------- */
  void AudioResetCheckTime()
    { ctpNextCheck = cmHiRes.ClockGetTime() + acdCheckRate.load(); }
  /* -- ReInit requested --------------------------------------------------- */
  void AudioDoReInit() try
  { // Log reinitialisation
    cLog->LogDebugSafe("Audio class reinitialising...");
    // De-initialise audio thread
    cAudio->AudioDeInitThread();
    // Unload all buffers for streams and samples and destroy all sources
    VideoDeInitAudio();
    StreamDeInit();
    SourceDeInit();
    SampleDeInit();
    // Deinit and reinit context
    AudioDeInitContext();
    AudioInitContext();
    // Reinitialise volume levels
    AudioSetVolume(cMixer->MixerGetGlobalVolume());
    SampleSetVolume(cMixer->MixerGetSampleVolume());
    StreamSetVolume(cMixer->MixerGetStreamVolume());
    VideoSetVolume(cMixer->MixerGetVideoVolume());
    // Re-create all buffers for streams and samples
    SampleReInit();
    SourceReInit();
    StreamReInit();
    VideoReInitAudio();
    // Init monitoring thread
    AudioInitThread();
    // Remove reinitialisation flag
    cOal->FlagClear(AFL_REINIT);
    // Log status
    cLog->LogInfoSafe("Audio class reinitialised.");
    // Send lua event with the device type not set
    lfOnUpdate.LuaFuncDispatch();
  } // Exception occured
  catch(...)
  { // Remove reinitialisation flag and re-throw exception
    cOal->FlagClear(AFL_REINIT);
    throw;
  }
  /* -- ReInit requested --------------------------------------------------- */
  void AudioOnReInit(const EvtMainEvent&) { AudioDoReInit(); }
  /* -- Thread main function with system events support -------------------- */
  ThreadFlagsType AudioThreadMainSysEvents(Thread &) try
  { // Loop forever until thread exit signalled.
    while(tThread.ThreadShouldNotExit())
    { // Manage stream classes
      StreamManage();
      // Suspend thread for the user requested time
      StdSuspend(acdThreadDelay.load());
    } // Terminate thread
    return TS_OK;
  } // exception occured in this thread
  catch(const StdException &eReason)
  { // Report error
    cLog->LogErrorExSafe("(AUDIO SE THREAD EXCEPTION) $", eReason);
    // Restart the thread
    return TS_RETRY;
  }
  /* -- Verification of context -------------------------------------------- */
  bool AudioVerify()
  { // Ignore if next check time not met
    if(cmHiRes.ClockGetTime() < ctpNextCheck) return true;
    // Number of discrepancies found. If there is no such device in the current
    // device list, or the current device item does not equal to the newly
    // detected item, then that is a discrepancy.
    size_t stDiscrepancies = 0;
    // Grab list of playback devices and if we found them?
    if(const char *cpList =
      cOal->OalGetNullContextString(cOal->OalGetQueryMethod()))
    { // Number of new items detected
      size_t stIndex = 0;
      // For each playback device, is the first character valid?
      while(*cpList)
      { // Is index valid?
        if(stIndex >= AudioGetNumPbkDevices())
        { // Log warning and add to discrepancy list
          ++stDiscrepancies;
          cLog->LogDebugExSafe("Audio thread discrepancy $: "
            "Device index $ over limit of $!",
            stDiscrepancies, stIndex, AudioGetNumPbkDevices());
        } // Is the device name the same
        else if(AudioGetPbkDevices()[stIndex] != cpList)
        { // Log warning and add to discreprency list
          ++stDiscrepancies;
          cLog->LogDebugExSafe("Audio thread discrepancy $: "
            "Expected device '$' at $, not '$'!",
            stDiscrepancies, AudioGetPbkDevices()[stIndex], stIndex, cpList);
        } // Jump to next item
        cpList += strlen(cpList) + 1;
        // increment device index
        ++stIndex;
      }
      // If the number of items in the newly detected list doesn't match
      // the number of items in the current list then that is another
      // discrepancy.
      if(stIndex != AudioGetNumPbkDevices())
      { // Log warning and add to discrepancy list
        ++stDiscrepancies;
        cLog->LogDebugExSafe("Audio thread discrepancy $: "
          "Detected $ devices and had $ before!",
            stDiscrepancies, stIndex, AudioGetNumPbkDevices());
      }
    } // No newly detected list and have items in current list? Fail!
    else if(AudioGetNumPbkDevices())
    { // Log warning and add to discrepancy list
      ++stDiscrepancies;
      cLog->LogDebugExSafe("Audio thread discrepancy $: "
        "$ new devices detected!",
        stDiscrepancies, AudioGetNumPbkDevices());
    } // If there are discrepancies, then we need to restart the subsystem.
    if(stDiscrepancies)
    { // Send message to log
      cLog->LogWarningExSafe(
        "Audio thread restarting on $ device discrepancies!", stDiscrepancies);
      // Send event to reset audio
      cEvtMain->EvtCoreAdd(EMC_AUD_REINIT);
      // Terminate this thread
      return false;
    } // Check again in a few seconds
    AudioResetCheckTime();
    // Audio context still valid, continue monitoring
    return true;
  }
  /* -- Thread main function with no system events support ----------------- */
  ThreadFlagsType AudioThreadMainNoSysEvents(Thread &) try
  { // Enumerate...
    for(AudioResetCheckTime();             // Reset device list check time
        tThread.ThreadShouldNotExit();     // Enum until thread exit signalled
        StdSuspend(acdThreadDelay.load())) // Suspend thread pecified time
    { // Manage all streams audio.
      StreamManage();
      // Verify the hardware setup and reset if there are any descreprencies.
      // If there were no descreprencies detected then loop again.
      if(AudioVerify()) continue;
      // Put in infinite loop and wait for the reinit function to request
      // termination of this thread
      while(tThread.ThreadShouldNotExit()) StdSuspend(cdDiscWait);
      // Thread terminate request recieved, now break the loop.
      break;
    } // Terminate thread
    return TS_OK;
  } // exception occured in this thread
  catch(const StdException &eReason)
  { // Report error and restart the thread
    cLog->LogErrorExSafe("(AUDIO NSE THREAD EXCEPTION) $", eReason);
    return TS_RETRY;
  }
  /* -- Event function (switch to this call) ------------------------------- */
  static void AudioOnEvent(const ALCenum aleEventType,
    const ALCenum aleDeviceType, ALCdevice*const alcNDevice,
    const ALCsizei alcsiLength, const ALCchar*const cpMessage, void*const)
      noexcept
  { // Create string view of message and log the event
    const StdStringView ssvMsg{ cpMessage, static_cast<size_t>(alcsiLength) };
    // Log event text to say we processed the event successfully.
    cLog->LogDebugExSafe(
      "Audio received system event $<0x$$> with device type $$<0x$$>...\n"
      "- $.", aleEventType, StdIOSHex, aleEventType, StdIOSDec,
              aleDeviceType, StdIOSHex, aleDeviceType, ssvMsg);
    // Currently 'aleEventType' is bugged and shows removed even when added.
    // Send event to process the event
    switch(aleDeviceType)
    { // It was a playback device?
      case ALC_PLAYBACK_DEVICE_SOFT:
        // Send playback devices updated event and break
        cEvtMain->EvtCoreAdd(EMC_AUD_PDUPDATED,
          reinterpret_cast<void*>(alcNDevice));
        break;
      // It was a capture device?
      case ALC_CAPTURE_DEVICE_SOFT:
        // Send capture devices updated event and break
        cEvtMain->EvtCoreAdd(EMC_AUD_CDUPDATED,
          reinterpret_cast<void*>(alcNDevice));
        break;
      // Unknown device?
      default: break;
    }
  }
  /* -- Get guest function callbacks ------------------------------- */ public:
  LuaFunc &AudioGetUpdateFunc() { return lfOnUpdate; }
  /* -- Init context ------------------------------------------------------- */
  void AudioInitContext()
  { // Log that we are initialising
    cLog->LogDebugSafe("Audio context initialising...");
    // Enumerate devices
    AudioEnumPlaybackDevices();
    AudioEnumCaptureDevices();
    // Log the number of devices we enumerated
    cLog->LogInfoExSafe(
      "Audio enumerated $ playback and $ capture devices...",
      AudioGetNumPbkDevices(), AudioGetNumCapDevices());
    // Holding current device name
    StdString strDevice;
    // If -1 is not set (use specific device)
    if(stDevice != StdNPos)
    { // Invalid device? Use default device!
      if(stDevice >= AudioGetNumPbkDevices())
      { // Log that the device id is invalid
        cLog->LogInfoExSafe("- Selected playback device $ is invalid!",
          stDevice);
        // Set to default device
        stDevice = StdNPos;
      } // Not invalid device?
      else
      { // Set the name of the device selected
        strDevice = AudioGetPbkDeviceById(stDevice);
        // Log which device we're using
        cLog->LogInfoExSafe(
          "- Selected playback device $: $.", stDevice, strDevice);
      }
    } // Default device so log that we'll open the default device
    else cLog->LogInfoSafe(
      "- Default playback device selected.");
    // Initialise the audio device and context
    cOal->OalInit(strDevice.empty() ? nullptr : strDevice.data());
    // Allocate sources data and log error if invalid
    if(!SourceAlloc(cSources->stSources))
      cLog->LogWarningExSafe(
        "Source failed to preallocate $ sources ($ maximum)!",
        cSources->stSources, cOal->OalGetMaxMonoSources());
    // Set parameters and check for errors
    AudioSetDistanceModel(AL_NONE);
    AudioSetPosition(0.0f, 0.0f, 0.0f);
    AudioSetVelocity(0.0f, 0.0f, 0.0f);
    AudioSetOrientation(0.0f, 0.0f, 1.0f, 0.0f, -1.0f, 0.0f);
    // Log that we are initialised
    cLog->LogDebugSafe("Audio context initialised.");
  }
  /* -- De-initialise the context ------------------------------------------ */
  void AudioDeInitContext()
  { // De-initialise the context and reinit members
    cOal->OalDeInit();
    AudioGetPbkDevices().clear();
    AudioGetCapDevices().clear();
  }
  /* -- Enumerate devices generic ------------------------------------------ */
  template<class ListType> requires StdHasDataSize<ListType>
    void AudioEnumDevices(const StdStringView &ssvType,
      const ALenum eQueryType, ListType &ltDevices)
  { // Log enumerations
    cLog->LogDebugExSafe("Audio enumerating $ devices...", ssvType);
    // For some reason, this call is sometimes failing, probably because
    // another process is enumerating the list, so we'll do a retry loop.
    // Try to grab list of playback devices three times before failing.
    for(size_t stIndex = 0; stIndex < 3; ++stIndex, StdSuspend())
    { // Get list of devices and break if succeeded
      if(const char *cpList =
        cOal->OalGetNullContextString<const char*const>(eQueryType))
      { // Parse the first item and if it is not empty?
        Next: const StdStringView &ssvRef = cpList;
        if(!ssvRef.empty())
        { // Print the device and its identifier
          cLog->LogDebugExSafe("- $: $.", ltDevices.size(), ssvRef);
          // Put it in the list
          ltDevices.emplace(ltDevices.cend(), ssvRef);
          // Move list onwards
          cpList += ssvRef.length() + 1;
          // Goto next device
          goto Next;
        } // Recover unused memory and return
        return ltDevices.shrink_to_fit();
      } // Report that the attempt failed
      cLog->LogWarningExSafe(
        "Audio attempt $ failed on $ device enumeration, retrying...",
        stIndex + 1, ssvType);
    } // Problems, problems
    cLog->LogWarningExSafe("Audio failed to access $ devices list.", ssvType);
  }
  /* -- Enumerate capture devices ------------------------------------------ */
  void AudioEnumCaptureDevices()
    { AudioEnumDevices("capture", ALC_CAPTURE_DEVICE_SPECIFIER,
        AudioGetCapDevices()); }
  /* -- Enumerate playback devices ----------------------------------------- */
  void AudioEnumPlaybackDevices()
    { cOal->OalDetectEnumerationMethod();
      AudioEnumDevices("playback", cOal->OalGetQueryMethod(),
        AudioGetPbkDevices()); }
  /* -- Set distance model ------------------------------------------------- */
  void AudioSetDistanceModel(const ALenum eModel) const
    { AL(cOal->OalSetDistanceModel(eModel),
        "Failed to set audio distance model!", "Model", eModel); }
  /* -- Set listener position ---------------------------------------------- */
  void AudioSetPosition(const ALfloat alfX, const ALfloat alfY,
    const ALfloat alfZ) const
  { AL(cOal->OalSetListenerPosition(alfX, alfY, alfZ),
      "Failed to set audio listener position!",
      "X", alfX, "Y", alfY, "Z", alfZ); }
  /* -- Set listener velocity ---------------------------------------------- */
  void AudioSetVelocity(const ALfloat alfX, const ALfloat alfY,
    const ALfloat alfZ) const
  { AL(cOal->OalSetListenerVelocity(alfX, alfY, alfZ),
      "Failed to set audio velocity!",
      "X", alfX, "Y", alfY, "Z", alfZ); }
  /* -- Set listener orientation ------------------------------------------- */
  void AudioSetOrientation(const ALfloat alfX1, const ALfloat alfY1,
    const ALfloat alfZ1, const ALfloat alfX2, const ALfloat alfY2,
    const ALfloat alfZ2) const
  { // Build orientation array and commit it
    const StdArray<const ALfloat, 6>
      aOr{ alfX1, alfY1, alfZ1, alfX2, alfY2, alfZ2 };
    AL(cOal->OalSetListenerVectors(AL_ORIENTATION, aOr.data()),
      "Failed to set audio orientation!",
      "X1", alfX1, "Y1", alfY1, "Z1", alfZ1,
      "X2", alfX2, "Y2", alfY2, "Z2", alfZ2);
  }
  /* -- Get current playback device ---------------------------------------- */
  const StdString AudioGetPbkDeviceById(const size_t stId) const
  { // Return device name if in range else report error
    if(stId < AudioGetNumPbkDevices()) return AudioGetPbkDevices()[stId];
    XC("Specified audio playback device id out of range!",
      "Index", stId, "Count", AudioGetNumPbkDevices());
  }
  /* -- Return device structures ------------------------------------------- */
  const StrVector &AudioGetPbkDevices() const { return svPBDevices; }
  StrVector &AudioGetPbkDevices() { return svPBDevices; }
  const StrVector &AudioGetCapDevices() const { return svCTDevices; }
  StrVector &AudioGetCapDevices() { return svCTDevices; }
  /* -- Get device structure sizes ----------------------------------------- */
  size_t AudioGetNumPbkDevices() const { return AudioGetPbkDevices().size(); }
  size_t AudioGetNumCapDevices() const { return AudioGetCapDevices().size(); }
  /* -- Send init signal --------------------------------------------------- */
  bool AudioReInit()
  { // Return if signal already set to reinitialise
    if(cOal->FlagIsSet(AFL_REINIT)) return false;
    // Set the signal to reinit (it will get unset when reinitialised)
    cOal->FlagSet(AFL_REINIT);
    // Send event to reinitialise audio
    cEvtMain->EvtCoreAdd(EMC_AUD_REINIT);
    // Event sent
    return true;
  }
  /* -- Stop all sounds ---------------------------------------------------- */
  static void AudioStopAll() { VideoStop(); StreamStop(); SampleStop(); }
  /* -- Init --------------------------------------------------------------- */
  void AudioDeInit()
  { // Ignore if class already deinitialised
    if(IHNotDeInitialise()) return;
    // Log subsystem
    cLog->LogDebugSafe("Audio class shutting down...");
    // DeInit thread
    AudioDeInitThread();
    // Unload all Video, Stream, Sample and Source classes. All these should
    // already by zero size at this point but they all rely on this class so we
    // should make sure they're all loaded just incase.
    cVideos->CollectorDestroyUnsafe();
    cStreams->CollectorDestroyUnsafe();
    cSamples->CollectorDestroyUnsafe();
    cSources->CollectorDestroyUnsafe();
    // Unload handles
    AudioDeInitContext();
    // Report error code
    cLog->LogDebugSafe("Audio class shutdown finished.");
  }
  /* -- Init --------------------------------------------------------------- */
  void AudioInit()
  { // Class initialised
    IHInitialise();
    // Log subsystem
    cLog->LogDebugSafe("Audio class initialising...");
    // Init context and thread
    AudioInitContext();
    // Enable the audio device change event
    ALC(cOal->OalSetEventCallback(
      reinterpret_cast<ALCEVENTPROCTYPESOFT>(AudioOnEvent), this),
      "Failed to set system event callback!");
    // Start the monitoring thread
    AudioInitThread();
    // Log status
    cLog->LogDebugSafe("Audio class initialised.");
  }
  /* -- Default constructor ------------------------------------- */ protected:
  Audio() :
    /* -- Initialisers ----------------------------------------------------- */
    GCHelper{ this, &cAudio },         // Initialise global pointer
    InitHelper{ __FUNCTION__ },        // Initialise class name
    EvtMainRegAuto{ cEvtMain, {        // Initialise audio events
      { EMC_AUD_REINIT,    bind(&Audio::AudioOnReInit,           this, _1) },
      { EMC_AUD_PDUPDATED, bind(&Audio::AudioOnPbkDeviceUpdated, this, _1) },
      { EMC_AUD_CDUPDATED, bind(&Audio::AudioOnCapDeviceUpdated, this, _1) }
    } },
    tThread{ "audio", STP_AUDIO },     // Initialise thread priority level
    cdDiscWait{ cd100MS },             // Initialise discrepency sleep time
    ctfThSysEvts{ bind(&Audio::AudioThreadMainSysEvents, this, _1) },
    ctfThNoSysEvts{ bind(&Audio::AudioThreadMainNoSysEvents, this, _1) },
    stDevice(StdNPos),                 // Chosen interface ID initialised later
    svPBDevices{ 10 },                 // Reserve 10 playback devices
    svCTDevices{ 10 },                 // Reserve 10 capture devices
    lfOnUpdate{ "OnAudUpdate" }        // On update event
    /* -- No code ---------------------------------------------------------- */
    {}
  /* -- Destructor --------------------------------------------------------- */
  DTORHELPER(~Audio, AudioDeInit())
  /* --------------------------------------------------------------- */ public:
  CVarReturn SetAudCheckRate(const unsigned uTime)
    { return CVarSimpleSetIntNLG(acdCheckRate, milliseconds{ uTime }, cd100MS,
        cd60S); }
  /* ----------------------------------------------------------------------- */
  CVarReturn SetAudThreadDelay(const unsigned uTime)
    { return CVarSimpleSetIntNG(acdThreadDelay, milliseconds{ uTime }, cd1S); }
  /* ----------------------------------------------------------------------- */
  CVarReturn SetInterface(const size_t stNDevice)
    { stDevice = stNDevice; return ACCEPT; }
  /* -- Set global volume -------------------------------------------------- */
  CVarReturn AudioSetVolume(const ALfloat alfVolume)
  { // Ignore if invalid value
    if(alfVolume < 0.0f || alfVolume > 1.0f) return DENY;
    // Store volume
    cMixer->MixerSetGlobalVolume(alfVolume);
    // Update volumes on streams and videos
    StreamCommitVolume();
    VideoCommitVolume();
    SampleUpdateVolume();
    // Done
    return ACCEPT;
  }
};/* ----------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
