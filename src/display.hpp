/* == DISPLAY.HPP ========================================================== **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This module handles window creation and manipulation via the GLFW   ## **
** ## library.                                                            ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace IDisplay {                   // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace ICommon::P;            using namespace IConGraph::P;
using namespace IConsole::P;           using namespace ICoord::P;
using namespace ICVarDef::P;           using namespace ICVarLib::P;
using namespace ICVars::P;             using namespace IDim::P;
using namespace IDimCoord::P;          using namespace IDir::P;
using namespace IEvtMain::P;           using namespace IEvtWin::P;
using namespace IFboCore::P;           using namespace IFlags::P;
using namespace IGCHelper::P;          using namespace IGlFW::P;
using namespace IGlFWBase::P;          using namespace IGlFWCursor::P;
using namespace IGlFWMonitor::P;       using namespace IHelper::P;
using namespace IImage::P;             using namespace IImageDef::P;
using namespace IImageSlot::P;         using namespace IInput::P;
using namespace ILog::P;               using namespace ILookupArray::P;
using namespace ILuaFunc::P;           using namespace ILuaUtil::P;
using namespace IMetadata::P;          using namespace IMutex::P;
using namespace IStd::P;               using namespace IString::P;
using namespace ISystem::P;            using namespace ISysUtil::P;
using namespace IToken::P;             using namespace IUtil::P;
using namespace LOgl::Types;
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* -- Public typedefs ------------------------------------------------------ */
BUILD_FLAGS(unsigned, Display,         // Display flags
  /* -- Active flags ------------------------------------------------------- */
  DF_NONE            {DisplayFlag[0]}, // No display flags
  DF_FOCUSED         {DisplayFlag[1]}, // Window is focused?
  DF_EXCLUSIVE       {DisplayFlag[2]}, // Exclusive mode full-screen?
  DF_NATIVEFS        {DisplayFlag[3]}, // Full-screen locked?
  DF_INFULLSCREEN    {DisplayFlag[4]}, // Window is actually in fullscreen?
  /* -- End-user configuration flags --------------------------------------- */
  DF_HIDPI          {DisplayFlag[15]}, // Use HIDPI mode on MacOS
  DF_FORWARD        {DisplayFlag[16]}, // Use forward compatible context?
  DF_DOUBLEBUFFER   {DisplayFlag[17]}, // Use double-buffering?
  DF_AUTOICONIFY    {DisplayFlag[18]}, // Automatic minimise?
  DF_AUTOFOCUS      {DisplayFlag[19]}, // Focus on show?
  DF_SIZABLE        {DisplayFlag[20]}, // Window is resizable?
  DF_FLOATING       {DisplayFlag[21]}, // Always on top?
  DF_BORDER         {DisplayFlag[22]}, // Window has a border?
  DF_MINFOCUS       {DisplayFlag[23]}, // Minimize on lose focus?
  DF_SRGB           {DisplayFlag[24]}, // SRGB namespace is enabled?
  DF_GASWITCH       {DisplayFlag[25]}, // Graphics switching enabled?
  DF_FULLSCREEN     {DisplayFlag[26]}, // Full-screen mode set?
  DF_CLOSEABLE      {DisplayFlag[27]}, // Window is closable?
  DF_STEREO         {DisplayFlag[28]}, // Stereo mode enabled?
  DF_DEBUG          {DisplayFlag[29]}, // OpenGL debug context?
  DF_TRANSPARENT    {DisplayFlag[30]}, // Window transparency enabled?
  DF_NOERRORS       {DisplayFlag[31]}, // No opengl errors?
  DF_MAXIMISED      {DisplayFlag[32]}  // Window maximised at start?
);/* ----------------------------------------------------------------------- */
/* -- Class prototype and global ------------------------------------------- */
class Display;                         // Class prototype
static Display *cDisplay = nullptr;    // Pointer to global class
/* -- Class body ----------------------------------------------------------- */
class Display :                        // Members initially private
  /* -- Base classes ------------------------------------------------------- */
  GCHelper<Display>,                   // Global pointer helper
  InitHelper,                          // Initialisation helper
  public DisplayFlags,                 // Display settings
  DimCoInt,                            // Requested window position and size
  public GlFWMonitors,                 // Monitor list data
  MutexLock,                           // Mutex for sychronising engine thread
  StdCondVar,                          // CV for sychronising engine thread
  EvtMainRegAuto,                      // Main events list to register
  EvtWinRegAuto                        // Window events list to register
{ /* -- Monitors and resolutions ------------------------------------------- */
  const GlFWMonitor *gfwmActive;       // Monitor selected
  const GlFWRes   *gfwrActive;         // Monitor resolution selected
  size_t           stMRequested,       // Monitor id request
                   stVRequested;       // Video mode requested
  AtomicBool       abUnsuspend;        // Request to un-suspend window thread
  /* -- Configuration ------------------------------------------------------ */
  DimGLFloat       dfMatrix,           // Currently selected frame-buffer dims
                   dfMatrixReq,        // Requested frame-buffer dimensions
                   dfWinScale;         // Active window scale dimensions
  GLfloat          fGamma;             // Monitor gamma setting
  CoordInt         ciPosition;         // Window position
  struct { int iMajor, iMinor;              } sVersion; // Requested GL version
  struct { int iRed, iGreen, iBlue, iAlpha; } sDepth;   // Requested bit-depth
  int              iApi,               // Selected API from GLFW
                   iProfile,           // Selected profile for the context
                   iRobustness,        // Selected context robustness
                   iRelease,           // Selected context release behaviour
                   iSamples;           // FSAA setting to use
  /* -- Icons -------------------------------------------------------------- */
  GlFWIconVector   gfwivIcons;         // Contiguous memory for glfw image data
  ImageVector      ivIcons;            // Image icon data
  /* -- Event function references ------------------------------------------ */
  LuaFunc          lrFocused,          // Focused function callback
                   lrMoved,            // Moved function callback
                   lrResized,          // Resize function callback
                   lrScaled;           // Dpi scale function callback
  /* -- Public typedefs -------------------------------------------- */ public:
  enum FSType {                        // Available window types
    /* --------------------------------------------------------------------- */
    FST_STANDBY,                       // [0] Full-screen type is not set
    FST_WINDOW,                        // [1] Window/desktop mode
    FST_EXCLUSIVE,                     // [2] Exclusive full-screen mode
    FST_BORDERLESS,                    // [3] Borderless full-screen mode
    FST_NATIVE,                        // [4] Native full-screen mode (MacOS)
    FST_MAX,                           // [5] Number of id's
    /* --------------------------------------------------------------------- */
  } fsType;                            // Current value
  /* -- Display class ------------------------------------------------------ */
  using FSTStrings = LookupArray<FST_MAX>; // List of FST_ id strings typedef.
  const FSTStrings fstStrings;             // " container
  /* -- Check if window moved ------------------------------------- */ private:
  void DisplayOnMovedParse(const int iNewX, const int iNewY)
  { // Report change and update stored position co-ordinates
    cLog->LogDebugExSafe("Display changed window position from $x$ to $x$.",
      DisplayGetWinPosX(), DisplayGetWinPosY(), iNewX, iNewY);
    ciPosition.CoordSet(iNewX, iNewY);
  }
  /* -- Window moved request ----------------------------------------------- */
  void DisplayOnMoved(const EvtMainEvent &emeEvent)
  { // Get reference to actual arguments vector and parse the values
    const EvtMainArgs &emaArgs = emeEvent.eaArgs;
    const int iNewX = emaArgs[1].Int(), iNewY = emaArgs[2].Int();
    DisplayOnMovedParse(iNewX, iNewY);
    // Send resize event to Lua now
    lrMoved.LuaFuncDispatch(iNewX, iNewY);
  }
  /* -- Window set icon request -------------------------------------------- */
  void DisplayOnRqSetIcons(const EvtWinEvent&) { DisplayUpdateIcons(); }
  /* -- Window set set lock key mods state --------------------------------- */
  void DisplayOnRqSetLKMods(const EvtWinEvent &eweEvent)
  { // Set the new lock key mod state and log status
    cGlFW->WinSetLockKeyModsInputMode(eweEvent.eaArgs.front().Bool());
    cLog->LogDebugExSafe("Input updated lock key mod status to $.",
      StrFromBoolTF(cGlFW->WinIsLockKeyModsInputModeEnabled()));
  }
  /* -- Window set set cursor visibility ----------------------------------- */
  void DisplayOnRqSetCurVis(const EvtWinEvent &eweEvent)
  { // Get requested state and set the new input if we can and log status
    const bool bState = eweEvent.eaArgs.front().Bool();
    cGlFW->WinSetCursor(bState);
    cLog->LogDebugExSafe("Input updated cursor visibility status to $.",
      StrFromBoolTF(bState));
  }
  /* -- Window set raw mouse request --------------------------------------- */
  void DisplayOnRqSetRawMouse(const EvtWinEvent &eweEvent)
  { // If raw mouse support is supported?
    if(cGlFW->GlFWIsNotRawMouseMotionSupported()) return;
    // Set the new input if we can and log status
    cGlFW->WinSetRawMouseInputMode(eweEvent.eaArgs.front().Bool());
    cLog->LogDebugExSafe("Input updated raw mouse status to $.",
      StrFromBoolTF(cGlFW->WinIsRawMouseInputModeEnabled()));
  }
  /* -- On request window attenti on event --------------------------------- */
  void DisplayOnRqAttention(const EvtWinEvent&)
    { cGlFW->WinRequestAttention(); }
  /* -- On request window focus event -------------------------------------- */
  void DisplayOnRqFocus(const EvtWinEvent&) { cGlFW->WinFocus(); }
  /* -- On request window maximise event ----------------------------------- */
  void DisplayOnRqMaximise(const EvtWinEvent&) { cGlFW->WinMaximise(); }
  /* -- On request window minimise event ----------------------------------- */
  void DisplayOnRqMinimise(const EvtWinEvent&) { cGlFW->WinMinimise(); }
  /* -- On request window restore event ------------------------------------ */
  void DisplayOnRqRestore(const EvtWinEvent&) { cGlFW->WinRestore(); }
  /* -- Window set sticky keys request ------------------------------------- */
  void DisplayOnRqStickyKeys(const EvtWinEvent &eweEvent)
  { // Set the new input if we can and log status
    cGlFW->WinSetStickyKeysInputMode(eweEvent.eaArgs.front().Bool());
    cLog->LogDebugExSafe("Input updated sticky keys status to $.",
      StrFromBoolTF(cGlFW->WinIsStickyKeysInputModeEnabled()));
  }
  /* -- Window set sticky mouse request ------------------------------------ */
  void DisplayOnRqStickyMouse(const EvtWinEvent &eweEvent)
  { // Set the new input if we can and log status
    cGlFW->WinSetStickyMouseButtonsInputMode(eweEvent.eaArgs.front().Bool());
    cLog->LogDebugExSafe("Input updated sticky mouse status to $.",
      StrFromBoolTF(cGlFW->WinIsStickyMouseButtonsInputModeEnabled()));
  }
  /* -- Resend mouse position ---------------------------------------------- */
  void DisplayOnRqGetCurPos(const EvtWinEvent&)
    { cGlFW->WinSendMousePosition(); }
  /* -- Set mouse position ------------------------------------------------- */
  void DisplayOnRqSetCurPos(const EvtWinEvent &eweEvent)
    { cGlFW->WinSetCursorPos(eweEvent.eaArgs.front().Double(),
        eweEvent.eaArgs.back().Double()); }
  /* -- Window cursor request ---------------------------------------------- */
  void DisplayOnRqSetCurImg(const EvtWinEvent &eweEvent)
    { cGlFW->GlFWSetCursor(static_cast<GlFWCursorType>
        (eweEvent.eaArgs.front().SizeT())); }
  /* -- Window reset cursor request ---------------------------------------- */
  void DisplayOnRqResetCurImg(const EvtWinEvent&)
    { cGlFW->WinSetCursorGraphic(); }
  /* -- Checks if window was scaled ---------------------------------------- */
  void DisplayOnScaleParse(const float fNewWidth, const float fNewHeight)
  { // Report change and update the stored scale value
    cLog->LogInfoExSafe("Display changed window scale from $x$ to $x$.",
      DisplayGetWinScaleWidth(), DisplayGetWinScaleHeight(),
      fNewWidth, fNewHeight);
    dfWinScale.DimSet(fNewWidth, fNewHeight);
  }
  /* -- Window scale change request ---------------------------------------- */
  void DisplayOnScale(const EvtMainEvent &emeEvent)
  { // Get reference to actual arguments vector and send new values
    const EvtMainArgs &emaArgs = emeEvent.eaArgs;
    const float fWidth = emaArgs[1].Float(), fHeight = emaArgs[2].Float();
    DisplayOnScaleParse(fWidth, fHeight);
    // Dispatch event to lua
    lrScaled.LuaFuncDispatch(fWidth, fHeight);
  }
  /* -- Window limits change request --------------------------------------- */
  void DisplayOnRqSetLimits(const EvtWinEvent &eweEvent)
  { // Get reference to actual arguments vector
    const EvtWinArgs &ewaArgs = eweEvent.eaArgs;
    // Get the new limits
    const int iMinW = ewaArgs[0].Int(), iMinH = ewaArgs[1].Int(),
              iMaxW = ewaArgs[2].Int(), iMaxH = ewaArgs[3].Int();
    // Set the new limits
    cGlFW->WinSetLimits(iMinW, iMinH, iMaxW, iMaxH);
  }
  /* -- Window focus changedged and needs refreshing ----------------------- */
  void DisplayOnFocus(const EvtMainEvent &emeEvent)
  { // Compare state
    const int iState = emeEvent.eaArgs[1].Int();
    switch(iState)
    { // Focus restored?
      case GLFW_TRUE:
        // Window is focused
        if(FlagIsSet(DF_FOCUSED))
          return cLog->LogDebugSafe("Display window already focused.");
        FlagSet(DF_FOCUSED);
        cLog->LogDebugSafe("Display window focus restored.");
        break;
      // Focus lost?
      case GLFW_FALSE:
        // Window is on longer focused
        if(FlagIsClear(DF_FOCUSED))
          return cLog->LogDebugSafe("Display window already not focused.");
        FlagClear(DF_FOCUSED);
        cLog->LogDebugSafe("Display window focus lost.");
        break;
      // Unknown state?
      default:
        // Log the unknown state
        cLog->LogWarningExSafe("Display received unknown focus state $<0x$$>!",
          iState, StdIOSHex, iState);
        return;
    } // Dispatch event to lua
    lrFocused.LuaFuncDispatch(iState);
  }
  /* -- Window contents damaged and needs refreshing ----------------------- */
  void DisplayOnRefresh(const EvtMainEvent&)
  { // Compare draw setting
    if(cFboCore->FboCoreCannotDraw())
    { // Set to copy main FBO to the back buffer
      cFboCore->FboCoreClearDrawPartial();
      // Ask guest to update
      cFboCore->FboCoreSendRedrawEvent();
      // Log that we got this event
      cLog->LogDebugSafe("Display refresh request redrawing window contents.");
    } // Now redrawing because it's already set.
    else cLog->LogDebugSafe("Display refresh request already requested.");
  }
  /* == Check if window resized ============================================ */
  void DisplayOnResizedParse(const int iWidth, const int iHeight)
  { // Report change and update the stored position
    cLog->LogDebugExSafe("Display changed window size from $x$ to $x$.",
      cInput->DimGetWidth(), cInput->DimGetHeight(), iWidth, iHeight);
    cInput->DimSet(iWidth, iHeight);
  }
  /* -- On window resized callback ----------------------------------------- */
  void DisplayOnResized(const EvtMainEvent &emeEvent)
  { // Get reference to actual arguments vector and send to parser
    const EvtMainArgs &emaArgs = emeEvent.eaArgs;
    const int iWidth = emaArgs[1].Int(), iHeight = emaArgs[2].Int();
    DisplayOnResizedParse(iWidth, iHeight);
    // Send resize event to Lua now
    lrResized.LuaFuncDispatch(iWidth, iHeight);
  }
  /* -- On window closed callback ------------------------------------------ */
  void DisplayOnClose(const EvtMainEvent&)
  { // If window is not closable then ignore the event
    if(FlagIsClear(DF_CLOSEABLE)) return;
    // Send quit event
    cEvtMain->EvtMainRequestQuit();
  }
  /* -- Window iconified --------------------------------------------------- */
  void DisplayOnIconify(const EvtMainEvent &emeEvent)
  { // Get state and check it
    switch(const int iState = emeEvent.eaArgs[1].Int())
    { // Minimized? Log that we minimised and return
      case GLFW_TRUE:
        return cLog->LogDebugSafe("Display window state minimised.");
      // Restored? Redraw console at least and log event
      case GLFW_FALSE:
        cFboCore->FboCoreSetDraw();
        cLog->LogDebugSafe("Display window state restored.");
        break;
      // Unknown state so log it
      default:
        cLog->LogWarningExSafe("Display received unknown iconify state $.",
          iState);
        break;
    }
  }
  /* -- Enumerate monitors ------------------------------------------------- */
  void DisplayEnumerateMonitorsAndVideoModes()
  { // Log initial progress
    cLog->LogDebugSafe("Display now enumerating available displays...");
    // Refresh monitors data
    MonitorsRefresh();
    // Enumerate through each monitor detected
    StdForEach(seq, MonitorsBegin(), MonitorsEnd(),
      [](const GlFWMonitor &gfwmMon)
    { // Write information about the monitor
      cLog->LogDebugExSafe(
        "- Monitor $: $.\n"            "- Mode count: $.\n"
        "- Position: $x$.\n"           "- Dimensions: $$$x$\" ($x$mm).\n"
        "- Size: $\" ($mm).",
        gfwmMon.Index(), gfwmMon.Name(), gfwmMon.Count(), gfwmMon.CoordGetX(),
        gfwmMon.CoordGetY(), StdIOSFixed, StdIOSSetPrecision(1),
        gfwmMon.WidthInch(), gfwmMon.HeightInch(), gfwmMon.DimGetWidth(),
        gfwmMon.DimGetHeight(), gfwmMon.DiagonalInch(), gfwmMon.Diagonal());
      // Enumerate each resolution of the monitor
      StdForEach(seq, gfwmMon.Begin(), gfwmMon.End(),
        [&gfwmMon](const GlFWRes &gfwrRes)
      { // Log resolution data
        cLog->LogDebugExSafe("-- Mode $: $x$x$<RGB$$$> @ $Hz$.",
          gfwrRes.Index(), gfwrRes.Width(), gfwrRes.Height(), gfwrRes.Depth(),
          gfwrRes.Red(), gfwrRes.Green(), gfwrRes.Blue(), gfwrRes.Refresh(),
          &gfwrRes == gfwmMon.PrimaryPtr() ?
            " (Active)" : cCommon->CommonBlankStr());
      });
    }); // Custom monitor selected (-2) and valid monitor? Set it
    constexpr static size_t stM2 = StdMaxSizeT - 1;
    gfwmActive = (stMRequested < stM2 && stMRequested < MonitorsCount()) ?
      MonitorsGetPtr(stMRequested) : MonitorsPrimaryPtr();
    // Get selected screen resolution
    gfwrActive = (stVRequested < stM2 && stVRequested < gfwmActive->Count()) ?
      gfwmActive->GetPtr(stVRequested) : gfwmActive->PrimaryPtr();
    // Set exclusive full-screen mode flag if value is not -2
    FlagSetOrClear(DF_EXCLUSIVE, stVRequested != stM2);
    // Get primary monitor and mode
    const GlFWMonitor &gfwmPrimaryRef = MonitorsPrimary();
    const GlFWRes &gfwrPrimaryRef = gfwmPrimaryRef.Primary();
    // Write to log the monitor we are using
    cLog->LogInfoExSafe("Display finished enumerating $ displays...\n"
                        "- Selected monitor $: $ @$x$ ($$$\"x$\"=$\").\n"
                        "- Selected mode $: $x$x$bpp(R$G$B$) @$hz.",
      MonitorsCount(),
      gfwmActive->Index(), gfwmActive->Name(), gfwmActive->CoordGetX(),
        gfwmActive->CoordGetY(), StdIOSFixed, StdIOSSetPrecision(1),
        gfwmActive->WidthInch(), gfwmActive->HeightInch(),
        gfwmActive->DiagonalInch(),
      gfwrActive->Index(), gfwrActive->Width(), gfwrActive->Height(),
        gfwrActive->Depth(), gfwrActive->Red(), gfwrActive->Green(),
        gfwrActive->Blue(), gfwrActive->Refresh());
    cLog->LogDebugExSafe("- Primary monitor $: $ @$x$ ($$$\"x$\"=$\").\n"
                         "- Primary mode $: $x$x$bpp(R$G$B$) @$hz.",
      gfwmPrimaryRef.Index(), gfwmPrimaryRef.Name(),
        gfwmPrimaryRef.CoordGetX(), gfwmPrimaryRef.CoordGetY(), StdIOSFixed,
        StdIOSSetPrecision(1), gfwmPrimaryRef.WidthInch(),
        gfwmPrimaryRef.HeightInch(), gfwmPrimaryRef.DiagonalInch(),
      gfwrPrimaryRef.Index(), gfwrPrimaryRef.Width(), gfwrPrimaryRef.Height(),
        gfwrPrimaryRef.Depth(), gfwrPrimaryRef.Red(), gfwrPrimaryRef.Green(),
        gfwrPrimaryRef.Blue(), gfwrPrimaryRef.Refresh());
  }
  /* -- Monitors refresh requested ----------------------------------------- */
  void DisplayOnRqMonitors(const EvtWinEvent &)
  { // Lock mutex and make other requests wait
    MutexUniqueCall([this](UniqueLock &ulLock){
      // Log that we're processing a monitor change event
      cLog->LogDebugSafe("Display got monitor event, suspending engine...");
      // Capture exceptions so we can resume a suspended engine thread
      try
      { // Tell engine thread to suspend
        cEvtMain->EvtCoreAdd(EMC_SUSPEND, &abUnsuspend,
          static_cast<StdCondVar*>(this));
        // Wait for engine thread to tell us it's suspended
        wait(ulLock, [this]{ return abUnsuspend == true; });
        // Reset our unsuspension variable
        abUnsuspend = false;
        // Log that we're processing a monitor change event
        cLog->LogDebugSafe("Display acknowledged engine suspension.");
        // Enumerate monitors and video modes
        DisplayEnumerateMonitorsAndVideoModes();
        // Engine thread can continue
        cEvtMain->EvtMainUnsuspend();
        // Log that we're processing a monitor change event
        cLog->LogDebugSafe("Display finished processing monitor event.");
      } // Exception occured?
      catch(...)
      { // Reset our unsuspension variable
        abUnsuspend = false;
        // Engine thread can continue
        cEvtMain->EvtMainUnsuspend();
        // Throw exception to LUA
        throw;
      }
    });
  }
  /* -- Monitor changed ---------------------------------------------------- */
  void DisplayOnRqMonitor(const EvtWinEvent &eweEvent)
  { // Get reference to actual arguments vector
    const EvtMainArgs &emaArgs = eweEvent.eaArgs;
    // Get connected monitor name. Will be NULL if GLFW_CONNECTED
    if(const char*const cpName = emaArgs.front().CStr())
    { // Log if name is set or not?
      if(*cpName)
        cLog->LogInfoExSafe("Display detected new monitor '$'.", cpName);
      else cLog->LogInfoSafe("Display detected new unnamed monitor.");
    } // Get disconnected monitor data. Will be NULL if GLFW_DISCONNECTED
    else if(const GlFWMonitor *gfwmPtr = emaArgs.back().Ptr<GlFWMonitor>())
    { // If this was our monitor?
      if(gfwmPtr == gfwmActive)
      { // We recognise it so we can savely disconnect it
        cLog->LogInfoExSafe(
          "Display disconnected monitor '$', reinitialising...",
           gfwmPtr->Name());
        // The selected device is no longer valid so make sure it is
        // cleared so DisplayDeInit() doesn't try to restore gamma and crash
        // the whole engine with an exception.
        gfwmActive = nullptr;
        // Request soft reinitialisation of window
        cEvtMain->EvtMainRequestGLReInitWait();
        // Unsuspend the main thread and return
        return;
      } // Try to get monitor name and if found? Log the name.
      else cLog->LogInfoExSafe("Display disconnected monitor '$'.",
        gfwmActive->Name());
    } // Add event to refresh monitors
    cEvtWin->EvtWinAddUnblock(EWC_WIN_MONITORS);
  }
  /* -- Add event to reinit matrix ----------------------------------------- */
  void DisplayRequestMatrixReInit()
    { cEvtMain->EvtCoreAdd(EMC_VID_MATRIXREINIT); }
  /* -- Matrix reset requested --------------------------------------------- */
  void DisplayOnMatrixReset(const EvtMainEvent&)
  { // Force-reinitialise matrix
    DisplayCommitMatrix();
    // Inform lua scripts that they should redraw the framebuffer
    cFboCore->FboCoreSendRedrawEvent();
  }
  /* -- Frame buffer was reset --------------------------------------------- */
  void DisplayOnFBReset(const EvtMainEvent &emeEvent)
  { // Get reference to actual arguments vector
    const EvtMainArgs &emaArgs = emeEvent.eaArgs;
    // Get new frame buffer size and ignore bogus viewport values. When you
    // minimize a window, or when a window is first created but hidden, many
    // operating systems (including Windows and some Linux compositors) reduce
    // the framebuffer size to 1x1 or 0x0 to save memory and rendering power.
    // If your framebuffer size callback is active, it will capture this 1x1
    // size and overwrite your variables.
    int iWidth = emaArgs[1].Int(), iHeight = emaArgs[2].Int();
    if(iWidth <= 1 || iHeight <= 1) return;
    // Get addition position and window size data
    const int iWinX = emaArgs[3].Int(), iWinY = emaArgs[4].Int(),
              iWinWidth = emaArgs[5].Int(), iWinHeight = emaArgs[6].Int();
    const float fScaleWidth = emaArgs[7].Float(),
                fScaleHeight = emaArgs[8].Float();
    // Log new viewport
    cLog->LogDebugExSafe(
      "Display received new frame buffer size of $x$ (P:$x$;W:$x$;S:$x$).",
      iWidth, iHeight, iWinX, iWinY, iWinWidth, iWinHeight,
      fScaleWidth, fScaleHeight);
    // This code is only for MacOS system because it has a native FS mode
#if defined(MACOS)
    // Frame buffer is covering the entire screen?
    if(!iWinX && !iWinY && gfwrActive->IsDim(iWinWidth, iWinHeight))
    { // We don't recognise the full-screen?
      if(FlagIsClear(DF_INFULLSCREEN))
      { // Now a native borderless full-screen window
        fsType = FST_NATIVE;
        // In native full-screen mode also reinit the console FBO as well.
        FlagSet(DF_INFULLSCREEN | DF_NATIVEFS);
        // Log non-standard full-screen switch
        cLog->LogDebugSafe("Display received external full-screen switch!");
        // Update viewport and check if window moved/resized as glfw wont
        goto UpdateViewport;
      }
    } // Full-screen mode flag is set?
    else if(FlagIsSet(DF_INFULLSCREEN))
    { // Now a normal window again
      fsType = FST_WINDOW;
      // Not in native full-screen mode and reinit console FBO
      FlagClear(DF_INFULLSCREEN | DF_NATIVEFS);
      // Log non-standard full-screen switch
      cLog->LogDebugSafe("Display received external desktop switch!");
      // Update viewport jump from above if/condition scope
      UpdateViewport:
      // Check if window moved/resized as glfw wont send these
      DisplayOnMovedParse(iWinX, iWinY);
      DisplayOnResizedParse(iWinWidth, iWinHeight);
      DisplayOnScaleParse(fScaleWidth, fScaleHeight);
    } // Clear native flag otherwise
    else if(FlagIsSet(DF_NATIVEFS)) FlagClear(DF_NATIVEFS);
#endif
    // Reinit the console fbo if a new main framebuffer was reinitialised?
    if(cFboCore->FboCoreAutoViewport(iWidth, iHeight))
      return cConGfx->ConGfxInitFBO();
    // A new main framebuffer wasn't reinitialised?
    cConsole->SetRedrawIfEnabled();
  }
  /* -- Window size requested ---------------------------------------------- */
  void DisplayOnRqResize(const EvtWinEvent &eweEvent)
  { // Get reference to actual arguments vector and send the new size to GLFW
    const EvtWinArgs &ewaArgs = eweEvent.eaArgs;
    cGlFW->WinSetSize({ ewaArgs.front().Int(), ewaArgs.back().Int() });
  }
  /* -- Window move requested ---------------------------------------------- */
  void DisplayOnRqMove(const EvtWinEvent &eweEvent)
  { // Get reference to actual arguments vector and send new position to GLFW
    const EvtWinArgs &ewaArgs = eweEvent.eaArgs;
    cGlFW->WinSetPos({ ewaArgs.front().Int(), ewaArgs.back().Int() });
  }
  /* -- Window centre request ---------------------------------------------- */
  void DisplayOnRqCentre(const EvtWinEvent&)
    { cGlFW->WinSetPos(DisplayGetCentreCoords(*cInput)); }
  /* -- Window reset requested --------------------------------------------- */
  void DisplayOnRqReset(const EvtWinEvent&)
  { // If in full screen mode, don't resize or move anything
    if(FlagIsSet(DF_INFULLSCREEN)) return;
    // Restore window visibility state
    cGlFW->WinRestore();
    // Get optimal window dimensions based on desktop dimensions and Set the
    // new window size and then use the coord translation function to calculate
    // optimal co-ordinates and dimensions for window and update window pos.
    const DimInt diSize{ DisplayTranslateUserSize() };
    cGlFW->WinSetSize(diSize);
    cGlFW->WinSetPos(DisplayTranslateUserCoords(diSize));
  }
  /* -- Toggle full-screen event (Engine thread) --------------------------- */
  void DisplayOnRqToggleFS(const EvtWinEvent &eweEvent)
  { // Ignore further requests if already restarting or using native fullscreen
    if(FlagIsSet(DF_NATIVEFS)) return;
    // What state was chosen?
    const bool bState = eweEvent.eaArgs.front().Bool();
    // Return if setting not different than actual
    if(FlagIsEqualToBool(DF_INFULLSCREEN, bState)) return;
    // On Linux?
#if defined(LINUX)
    // On Wayland, quit the thread becuase going back to window mode on
    // this platform is a little wierd and can cause problems
    if(GlFWIsWayland()) return cEvtMain->EvtMainRequestQuitThread();
#endif
    // Lock mutex and make other requests wait
    MutexUniqueCall([this, bState](UniqueLock &ulLock){
      // Log that we're processing a monitor change event
      cLog->LogDebugSafe("Display suspending engine pending window reinit...");
      // Capture exceptions so we can resume a suspended engine thread
      try
      { // Tell engine thread to suspend
        cEvtMain->EvtCoreAdd(EMC_SUSPEND, &abUnsuspend,
          static_cast<StdCondVar*>(this));
        // Wait for engine thread to tell us it's suspended
        wait(ulLock, [this]{ return abUnsuspend == true; });
        // Reset our unsuspension variable
        abUnsuspend = false;
        // Log that we're processing a monitor change event
        cLog->LogDebugSafe("Display acknowledged engine suspension.");
        // Update new fullscreen setting and reinitialise if successful
        DisplayReInitWindow(bState);
        // Engine thread can continue
        cEvtMain->EvtMainUnsuspend();
        // Log that we're processing a monitor change event
        cLog->LogDebugSafe("Display finished processing window reinit.");
      } // Exception occured?
      catch(...)
      { // Reset our unsuspension variable
        abUnsuspend = false;
        // Engine thread can continue
        cEvtMain->EvtMainUnsuspend();
        // Throw exception to LUA
        throw;
      }
    });
  }
  /* -- Apply gamma setting ------------------------------------------------ */
  void DisplayApplyGamma()
  { // Set gamma
    GlFWSetGamma(gfwmActive->Context(), fGamma);
    // Report
    cLog->LogDebugExSafe("Display set gamma to $$.", StdIOSFixed, fGamma);
  }
  /* -- Translate user specified window dimensions ------------------------- */
  DimInt DisplayTranslateUserSize() const
  { // Get window size specified by user and if optimal size requested?
    DimInt diOptimal{ *this };
    if(diOptimal.DimGetWidth() <= 0 && diOptimal.DimGetHeight() <= 0)
    { // Convert selected height to double as we need to use it twice
      const double dHeight = static_cast<double>(gfwrActive->Height());
      // Set the height to 80% of desktop height
      diOptimal.DimSetHeight(static_cast<int>(ceil(dHeight * 0.8)));
      // Now set the width based on desktop aspect ratio
      diOptimal.DimSetWidth(static_cast<int>(
        ceil(diOptimal.DimGetHeight<double>() *
          (static_cast<double>(gfwrActive->Width()) / dHeight))));
      // Report result
      cLog->LogDebugExSafe("Display calculated an optimal window size of $x$.",
        diOptimal.DimGetWidth(), diOptimal.DimGetHeight());
    } // User requested dimensions?
    else cLog->LogDebugExSafe(
      "Display using user specified dimensions of $x$.",
      diOptimal.DimGetWidth(), diOptimal.DimGetHeight());
    // Return new dimensions
    return diOptimal;
  }
  /* -- Get centre co-ordinates -------------------------------------------- */
  CoordInt DisplayGetCentreCoords(const DimInt &diSize) const
  { // If not in full-screen?
    if(FlagIsClear(DF_INFULLSCREEN))
    { // Return centre of screen if monitor selected
      if(gfwmActive->Context())
        return { (gfwrActive->Width() / 2) - (diSize.DimGetWidth() / 2),
                 (gfwrActive->Height() / 2) - (diSize.DimGetHeight() / 2) };
      // No monitor selected
      else cLog->LogWarningSafe(
        "Display class cannot centre the window without monitor data.");
    } // Return top-left of screen
    return {};
  }
  /* -- Translate co-ordinates --------------------------------------------- */
  CoordInt DisplayTranslateUserCoords(const DimInt &diSize) const
  { // If the user requested to centre the window then return the window
    // centered or return the user specified position
    return CoordGetX() == -2 || CoordGetY() == -2 ?
      DisplayGetCentreCoords(diSize) : static_cast<CoordInt>(*this);
  }
  /* -- Scale down requested window size ----------------------------------- */
  void DisplayScaleDownDimensions(DimInt &diReqSize)
  { // On Linux?
#if defined(LINUX)
    // Return if not using Wayland?
    if(GlFWIsNotWayland()) return;
    // Scale down on Wayland
    const DimFloat dfScale{ cGlFW->WinGetScale() };
    diReqSize.DimSet(
      static_cast<int>(ceil(diReqSize.DimGetWidth<float>() /
                            dfScale.DimGetWidth())),
      static_cast<int>(ceil(diReqSize.DimGetHeight<float>() /
                            dfScale.DimGetHeight())));
#else
    static_cast<void>(diReqSize);
#endif
  }
  /* -- Reinitialise window ------------------------------------------------ */
  void DisplayReInitWindow(const bool bState)
  { // If on Linux?
#if defined(LINUX)
    // Wayland cannot set floating attribute
    if(GlFWIsNotWayland())
#endif
    // Update user requested values for window attributes
    cGlFW->WinSetFloatingAttrib(FlagIsSet(DF_FLOATING));
    cGlFW->WinSetAutoIconifyAttrib(FlagIsSet(DF_AUTOICONIFY));
    cGlFW->WinSetFocusOnShowAttrib(FlagIsSet(DF_AUTOFOCUS));
    if(FlagIsSet(DF_AUTOFOCUS)) FlagSet(DF_FOCUSED);
    // Remove native and full-screen flags
    FlagClear(DF_NATIVEFS);
    // Window mode selected?
    if(!bState)
    { // Not in full-screen mode or native mode
      FlagClear(DF_INFULLSCREEN | DF_NATIVEFS);
      // Translate user specified window size
      DimInt diReqSize{ DisplayTranslateUserSize() };
      DisplayScaleDownDimensions(diReqSize);
      ciPosition.CoordSet(DisplayTranslateUserCoords(diReqSize));
      // Is a desktop mode window (Could change via DisplayOnFBReset())
      fsType = FST_WINDOW;
      // We need to adjust to the position of the currently selected monitor so
      // it actually appears on that monitor.
      ciPosition.CoordInc(*gfwmActive);
      // Log that we switched to window mode
      cLog->LogInfoExSafe("Display setting a $x$ desktop window at $x$...",
        diReqSize.DimGetWidth(), diReqSize.DimGetHeight(),
        DisplayGetWinPosX(), DisplayGetWinPosY());
      // Window mode so update users window border
      cGlFW->WinSetDecoratedAttrib(FlagIsSet(DF_BORDER));
      cGlFW->WinSetResizableAttrib(FlagIsSet(DF_SIZABLE));
      // Instruct glfw to change to window mode
      cGlFW->WinSetMonitor(nullptr, ciPosition, diReqSize, 0);
    } // Full-screen mode?
    else
    { // Chosen settings
      GLFWmonitor *mUsing;
      const char *cpType;
      // Exclusive full-screen window requested?
      if(FlagIsSet(DF_EXCLUSIVE))
      { // Set video mode and label
        mUsing = gfwmActive->Context();
        cpType = "exclusive";
        fsType = FST_EXCLUSIVE;
      } // Not exclusive full-screen mode?
      else
      { // Not using exclusive full-screen mode
        mUsing = nullptr;
        cpType = "borderless";
        fsType = FST_BORDERLESS;
        // Need to disable decoration and resizing
        cGlFW->WinSetDecoratedAttribDisabled();
        cGlFW->WinSetResizableAttribDisabled();
      } // Position is top-left in full-screen
      ciPosition.CoordSet();
      // Set initial window width and height
      DimInt diReqSize{ gfwrActive->Width(), gfwrActive->Height() };
      DisplayScaleDownDimensions(diReqSize);
      // Actually in full screen mode window
      FlagSet(DF_INFULLSCREEN);
      // Log that we are switching to full-screen mode. Casting requested
      // monitor and video mode to int so it displays as -1 and not max uint64.
      cLog->LogInfoExSafe("Display setting a $x$ $ full-screen window...",
        diReqSize.DimGetWidth(), diReqSize.DimGetHeight(), cpType);
      // Instruct glfw to set full-screen window
      cGlFW->WinSetMonitor(mUsing, ciPosition, diReqSize,
        gfwrActive->Refresh());
    } // Initialise required parameters
    cInput->DimSet();
    DimInt diFBSize;
    dfWinScale.DimSet();
    // Show the window
    cGlFW->WinShow();
    // Loop...
    do
    { // Process lingering window events and then grab window properties. This
      // is 'probably' only needed on slower systems or Wayland so we can make
      // sure we have all the data needed to setup the framebuffer properly.
      GlFWWaitEventsTimeout(0.01); // 10ms delay between attempts
      cInput->DimSet(cGlFW->WinGetSize());
      diFBSize.DimSet(cGlFW->WinGetFBSize());
      dfWinScale.DimSet(cGlFW->WinGetScale());
    } // ... Until all required properties are properly populated
    while(cInput->DimIsEqual(0, 0) ||
          dfWinScale.DimIsEqual(0.0f, 0.0f) ||
          diFBSize.DimIsEqual(0, 0));
    // Update the main FBO viewport size without scale
    cFboCore->FboCoreUpdateViewport(diFBSize.DimGetWidth(),
      diFBSize.DimGetHeight());
    // Check that cursor is in window
    double dX, dY; cGlFW->WinGetCursorPos(dX, dY);
    cInput->FlagSetOrClear(IF_MOUSEFOCUS,
      dX >= 0.0 && dY >= 0.0 &&
      dX < cInput->DimGetWidth<double>() &&
      dY < cInput->DimGetHeight<double>());
  }
  /* -- Get core guest callbacks ----------------------------------- */ public:
  LuaFunc &DisplayGetFocusedFunc() { return lrFocused; }
  LuaFunc &DisplayGetMovedFunc() { return lrMoved; }
  LuaFunc &DisplayGetResizedFunc() { return lrResized; }
  LuaFunc &DisplayGetScaledFunc() { return lrScaled; }
  /* -- Return selected monitor -------------------------------------------- */
  const GlFWMonitor *DisplayGetSelectedMonitor() const { return gfwmActive; }
  /* -- Return selected resolution ----------------------------------------- */
  const GlFWRes *DisplayGetSelectedRes() const { return gfwrActive; }
  /* -- Request from alternative thread to resize window ------------------- */
  void DisplayRequestResize(const int iW, const int iH)
    { cEvtWin->EvtWinAddUnblock(EWC_WIN_RESIZE, iW, iH); }
  /* -- Request from alternative thread to move window --------------------- */
  void DisplayRequestMove(const int iX, const int iY)
    { cEvtWin->EvtWinAddUnblock(EWC_WIN_MOVE, iX, iY); }
  /* -- Request the window set a new cursor graphic ------------------------ */
  void DisplayRequestSetCursor(const GlFWCursorType gctType)
    { cEvtWin->EvtWinAddUnblock(EWC_WIN_CURSET, gctType); }
  /* -- Request the window reset the cursor graphic ------------------------ */
  void DisplayRequestResetCursor()
   { cEvtWin->EvtWinAddUnblock(EWC_WIN_CURRESET); }
  /* -- Request from alternative thread to centre the window --------------- */
  void DisplayRequestCentre()
    { cEvtWin->EvtWinAddUnblock(EWC_WIN_CENTRE); }
  /* -- Request from alternative thread to reposition the window ----------- */
  void DisplayRequestReposition()
  { // If we're on Wayland, just perform a full-reset
    if(GlFWIsWayland()) return cEvtMain->EvtMainRequestQuitThread();
    // Reposition the window normally
    cEvtWin->EvtWinAddUnblock(EWC_WIN_RESET);
  }
  /* -- Request to minimise window ----------------------------------------- */
  void DisplayRequestMinimise()
    { cEvtWin->EvtWinAddUnblock(EWC_WIN_MINIMISE); }
  /* -- Request to maximise window ----------------------------------------- */
  void DisplayRequestMaximise()
    { cEvtWin->EvtWinAddUnblock(EWC_WIN_MAXIMISE); }
  /* -- Request to restore window ------------------------------------------ */
  void DisplayRequestRestore()
    { cEvtWin->EvtWinAddUnblock(EWC_WIN_RESTORE); }
  /* -- Request to focus window -------------------------------------------- */
  void DisplayRequestFocus()
    { cEvtWin->EvtWinAddUnblock(EWC_WIN_FOCUS); }
  /* -- Request for window attention --------------------------------------- */
  void DisplayRequestAttention()
    { cEvtWin->EvtWinAddUnblock(EWC_WIN_ATTENTION); }
  /* -- Return current video mode refresh rate ----------------------------- */
  int DisplayGetRefreshRate() { return gfwrActive->Refresh(); }
  /* -- Get selected monitor id -------------------------------------------- */
  int DisplayGetMonitorId() const { return gfwmActive->Index(); }
  /* -- Get selected video mode id ----------------------------------------- */
  int DisplayGetVideoModeId() const { return gfwrActive->Index(); }
  /* -- Init info ---------------------------------------------------------- */
  const StdString &DisplayGetMonitorName() const { return gfwmActive->Name(); }
  /* -- Commit current matrix size ----------------------------------------- */
  void DisplayCommitMatrix(const bool bForce = true) const
  { // Set the default matrix from the configuration and if it was changed
    // also update the consoles FBO too.
    if(cFboCore->FboCoreAutoMatrix(
         dfMatrix.DimGetWidth(), dfMatrix.DimGetHeight(), bForce))
      cConGfx->ConGfxInitFBO();
    // Else redraw the console if enabled
    else cConsole->SetRedrawIfEnabled();
  }
  /* -- Restore default matrix --------------------------------------------- */
  void DisplayCommitDefaultMatrix()
  { // Restore default dimensions as set from the manifest
    dfMatrix.DimSet(dfMatrixReq);
    // Restore matrix but don't need to reinit if size didn't change
    DisplayCommitMatrix(false);
  }
  /* -- Alter default matrix ----------------------------------------------- */
  bool DisplayAlterDefaultMatrix(const GLfloat fNewWidth,
    const GLfloat fNewHeight)
  { // If width changed?
    if(StdIsFloatNotEqual(fNewWidth, dfMatrix.DimGetWidth()))
    { // Update width and if height changed? Update the height
      dfMatrix.DimSetWidth(fNewWidth);
      if(StdIsFloatNotEqual(fNewHeight, dfMatrix.DimGetHeight()))
        dfMatrix.DimSetHeight(fNewHeight);
    } // If height changed? Update the height and fall through to reinit
    else if(StdIsFloatNotEqual(fNewHeight, dfMatrix.DimGetHeight()))
      dfMatrix.DimSetHeight(fNewHeight);
    // Not modified so don't change the FBO
    else return false;
    // Force reinitialise the matrix
    DisplayCommitMatrix(false);
    // Send event to addons that the matrix changed
    DisplayRequestMatrixReInit();
    // Success
    return true;
  }
  /* -- Update window icon ------------------------------------------------- */
  void DisplayUpdateIcons()
  { // This functionality throws a GLFW api error on MacOS so just NullOp it
#if !defined(MACOS)
    // If using interactive mode?
    if(cMetadata->MetadataIsGraphicalMode())
    { // Ignore if no icons
      if(gfwivIcons.empty()) return;
      // Using Linux?
# if defined(LINUX)
      // Return if using Wayland. It doesn't work with setting icons
      if(GlFWIsWayland()) return;
# endif
      // Capture exceptions and ask GLFW to set the icon
      try { cGlFW->WinSetIcon(UtilIntOrMax<int>(gfwivIcons.size()),
              gfwivIcons.data()); }
      // Exception occured? GLFW can throw GLFW_PLATFORM_ERROR on Wayland which
      // is absolutely retarded as is not consistent with other platforms such
      // as MacOS which will silently succeed
      catch(const StdException &eReason)
      { // Just log the error that occured
        cLog->LogWarningExSafe(
          "Display could not load $ icon files due to GlFW exception: $.",
          gfwivIcons.size(), eReason);
        // Done
        return;
      } // Report that we updated the icons
      cLog->LogInfoExSafe("Display updated $ windows icons." ,
        gfwivIcons.size());
      // Show details?
      if(cLog->LogHasLevel(LH_DEBUG))
        for(Image &imC : ivIcons)
        { // Get first icon and log data
          const ImageSlot &imsD = imC.ImageDataGetSlots().front();
          cLog->LogNLCDebugExSafe("- $x$x$: $.", imsD.DimGetWidth(),
            imsD.DimGetHeight(), imC.ImageDataGetBitsPerPixel(),
            imC.NameGet());
        }
    } // Using console mode
    else cSystem->UpdateIcons();
#endif
  }
  /* -- Set window icons --------------------------------------------------- */
  bool DisplaySetIcon(const StdStringView &ssvNames)
  { // Separate icon names and if we got an icon name? Since we are building
    // the file name list with StdStringView's, we have to finalise these
    // strings eventually because if they get to the file system C function, we
    // will have sent the full list of file names (ssvNames) instead since
    // those functions just parse the whole .data() part.
    if(const TokenStrView tsvIcons{ ssvNames, cCommon->CommonColon(), 3 })
    { // If using interactive mode?
      if(cMetadata->MetadataIsGraphicalMode())
      { // Clear images and icons
        gfwivIcons.clear();
        ivIcons.clear();
        // Create contiguous memory for glfw icon descriptors and icon data
        gfwivIcons.reserve(tsvIcons.size());
        ivIcons.reserve(tsvIcons.size());
        // Build icons
        for(const StdStringView &ssvName : tsvIcons)
        { // Check filename and load icon and force to RGB 32BPP. Note that
          DirVerifyFileNameIsValid(ssvName);
          // GLFW only accepts reversed 32BPP images in RGB order so we need to
          // force that by the image loader class too.
          const Image &imC = ivIcons.emplace_back(Image{ StdString{ ssvName },
            ImageFlagsConst{ IL_REVERSE | IL_TORGB | IL_TO32BPP }});
          // Add to the available images we loaded
          const ImageSlot &imsD = imC.ImageDataGetSlots().front();
          gfwivIcons.push_back({ imsD.DimGetWidth<int>(),
            imsD.DimGetHeight<int>(), imsD.MemPtr<unsigned char>() });
        }
      } // Not in interactive mode?
      else
      { // Only Win32 terminal windows can change the icon
#if defined(WINDOWS)
        // Have two icons at least?
        if(tsvIcons.size() >= 2)
        { // Get string and set small icon from the last icon specified
          const Image imC{ StdString{ tsvIcons.back() },
            ImageFlagsConst{ IL_REVERSE | IL_TOBGR } };
          const ImageSlot &imsD = imC.ImageDataGetSlots().front();
          cSystem->SetSmallIcon(imC.NameGet(), imsD.DimGetWidth(),
            imsD.DimGetHeight(), imC.ImageDataGetBitsPerPixel(), imsD);
        } // Set large icon from the first icon specified
        const Image imC{ StdString{ tsvIcons.front() },
          ImageFlagsConst{ IL_REVERSE | IL_TOBGR } };
        const ImageSlot &imsD = imC.ImageDataGetSlots().front();
        cSystem->SetLargeIcon(imC.NameGet(), imsD.DimGetWidth(),
          imsD.DimGetHeight(), imC.ImageDataGetBitsPerPixel(), imsD);
       // Not using windows?
#else
       // Log that we cannot set icons
       cLog->LogDebugSafe("Display cannot set icons on this mode and system.");
       // Windows check?
#endif
      } // Success
      return true;
    } // Failure
    return false;
  }
  /* -- Update icons and refresh icon if succeeded ------------------------- */
  void DisplaySetIconFromLua(const StdStringView &ssvNames)
    { if(DisplaySetIcon(ssvNames))
        return cEvtWin->EvtWinAddUnblock(EWC_WIN_SETICON); }
  /* -- Get window full-screen type ---------------------------------------- */
  FSType DisplayGetFSType() const { return fsType; }
  const StdStringView &DisplayGetFSTypeString(const FSType fsT) const
    { return fstStrings.LukArrayGet(fsT); }
  const StdStringView &DisplayGetFSTypeString() const
    { return DisplayGetFSTypeString(DisplayGetFSType()); }
  /* -- Get window position ------------------------------------------------ */
  int DisplayGetWinPosX() const { return ciPosition.CoordGetX(); }
  int DisplayGetWinPosY() const { return ciPosition.CoordGetY(); }
  float DisplayGetWinScaleWidth() const { return dfWinScale.DimGetWidth(); }
  float DisplayGetWinScaleHeight() const { return dfWinScale.DimGetHeight(); }
  /* -- ReInit ------------------------------------------------------------- */
  void DisplayReInit()
  { // Log progress
    cLog->LogDebugSafe("Display class reinitialising...");
    // Cancel window closure
    cGlFW->WinSetClose(false);
    // Enumerate monitors and video modes
    DisplayEnumerateMonitorsAndVideoModes();
    // Reinitialise the window
    DisplayReInitWindow(FlagIsSet(DF_INFULLSCREEN));
    // Log progress
    cLog->LogInfoSafe("Display class reinitialised.");
  }
  /* -- Init --------------------------------------------------------------- */
  void DisplayInit()
  { // Class initialised
    IHInitialise();
    // Log progress
    cLog->LogDebugSafe("Display class initialising...");
    // Enumerate monitors and video modes
    DisplayEnumerateMonitorsAndVideoModes();
    // Inform main FBO class of our transparency setting
    cFboCore->FboCoreGetMain().FboSetTransparency(FlagIsSet(DF_TRANSPARENT));
    // Set context settings
    cGlFW->GlFWSetAlphaBits(sDepth.iAlpha);
    cGlFW->GlFWSetAuxBuffers(0);
    cGlFW->GlFWSetBlueBits(sDepth.iBlue);
    cGlFW->GlFWSetClientAPI(iApi);
    cGlFW->GlFWSetCoreProfile(iProfile);
    cGlFW->GlFWSetCtxMajor(sVersion.iMajor);
    cGlFW->GlFWSetCtxMinor(sVersion.iMinor);
    cGlFW->GlFWSetDebug(FlagIsSet(DF_DEBUG));
    cGlFW->GlFWSetDepthBits(0);   // 2D framebuffer
    cGlFW->GlFWSetDoubleBuffer(FlagIsSet(DF_DOUBLEBUFFER));
    cGlFW->GlFWSetForwardCompat(FlagIsSet(DF_FORWARD));
    cGlFW->GlFWSetGPUSwitching(FlagIsSet(DF_GASWITCH));
    cGlFW->GlFWSetGreenBits(sDepth.iGreen);
    cGlFW->GlFWSetMaximised(FlagIsSet(DF_MAXIMISED));
    cGlFW->GlFWSetMultisamples(iSamples);
    cGlFW->GlFWSetNoErrors(FlagIsSet(DF_NOERRORS));
    cGlFW->GlFWSetRedBits(sDepth.iRed);
    cGlFW->GlFWSetRefreshRate(DisplayGetRefreshRate());
    cGlFW->GlFWSetRelease(iRelease);
#if defined(MACOS)
    cGlFW->GlFWSetRetinaMode(FlagIsSet(DF_HIDPI));
#endif
    cGlFW->GlFWSetRobustness(iRobustness);
    cGlFW->GlFWSetScaleMonitorEnabled();
    cGlFW->GlFWSetSRGBCapable(FlagIsSet(DF_SRGB));
    cGlFW->GlFWSetStencilBits(0); // Not used
    cGlFW->GlFWSetStereo(FlagIsSet(DF_STEREO));
    cGlFW->GlFWSetTransparency(
      cFboCore->FboCoreGetMain().FboIsTransparencyEnabled());
    // Set Apple operating system only settings
    // Get window name and use it for frame and instance name. It's assumed
    // that 'cpTitle' won't be freed while using it these two times.
    const char*const cpTitle = cCVars->CVarsGetCStrInternal(APP_TITLE);
    cGlFW->GlFWSetFrameName(cpTitle);
    // Initialise basic window. We will modify it after due to limitations in
    // this particular function. For example, this can't set the refresh rate.
    cSystem->WindowInitialised(cGlFW->WinInit(cpTitle, nullptr));
    // Grab information as required
    GlFWPollEvents();
    // Re-adjust the window
    DisplayReInitWindow(FlagIsSet(DF_FULLSCREEN));
    // Set forced aspect ratio
    cGlFW->WinSetAspectRatio(cCVars->CVarsGetStrInternal(WIN_ASPECT));
    // Update icons if there are some loaded by the cvars callbacks
    DisplayUpdateIcons();
    // Set default gamma for selected monitor
    DisplayApplyGamma();
    // Log progress
    cLog->LogInfoSafe("Display class initialised.");
  }
  /* -- DeInit ------------------------------------------------------------- */
  void DisplayDeInit()
  { // Ignore if class not initialised
    if(IHNotDeInitialise()) return;
    // Log progress
    cLog->LogDebugSafe("Display class deinitialising...");
    // Remove invalidated active flags
    FlagClear(DF_FOCUSED | DF_EXCLUSIVE | DF_INFULLSCREEN | DF_NATIVEFS);
    // Window type deinitialised
    fsType = FST_STANDBY;
    // Have window?
    if(cGlFW->WinIsAvailable())
    { // If we have monitor?
      if(gfwmActive)
      { // Restore gamma (this fails if theres no window).
        GlFWSetGamma(gfwmActive->Context(), 1.0);
        // Monitor no longer valid
        gfwmActive = nullptr;
      } // Tell system we destroyed the window
      cSystem->SetWindowDestroyed();
      // Actually destroy window
      cGlFW->WinDeInit();
    } // Don't have window
    else
    { // Skipped removal of window
      cLog->LogDebugSafe(
        "Display window handle and context destruction skipped.");
      // Can't restore gamma without window
      gfwmActive = nullptr;
    } // Clear selected video mode
    gfwrActive = nullptr;
    // Log progress
    cLog->LogInfoSafe("Display class deinitialised.");
  }
  /* -- Default constructor ------------------------------------- */ protected:
  Display() :
    /* --------------------------------------------------------------------- */
    GCHelper{ this, &cDisplay },       // Initialise global pointer
    InitHelper{ __FUNCTION__ },        // Send name to init helper
    DisplayFlags{ DF_NONE },           // No display flags set
    DimCoInt{ -1, -1, 0, 0 },          // Requested position and size
    EvtMainRegAuto{ cEvtMain, {        // Register main events
      { EMC_VID_FBREINIT,    bind(&Display::DisplayOnFBReset,    this,_1) },
      { EMC_VID_MATRIXREINIT,bind(&Display::DisplayOnMatrixReset,this,_1) },
      { EMC_WIN_CLOSE,       bind(&Display::DisplayOnClose,      this,_1) },
      { EMC_WIN_FOCUS,       bind(&Display::DisplayOnFocus,      this,_1) },
      { EMC_WIN_ICONIFY,     bind(&Display::DisplayOnIconify,    this,_1) },
      { EMC_WIN_MOVED,       bind(&Display::DisplayOnMoved,      this,_1) },
      { EMC_WIN_REFRESH,     bind(&Display::DisplayOnRefresh,    this,_1) },
      { EMC_WIN_RESIZED,     bind(&Display::DisplayOnResized,    this,_1) },
      { EMC_WIN_SCALE,       bind(&Display::DisplayOnScale,      this,_1) },
    } },
    EvtWinRegAuto{ cEvtWin, {          // Register window request events
      { EWC_WIN_ATTENTION,  bind(&Display::DisplayOnRqAttention,  this,_1) },
      { EWC_WIN_CENTRE,     bind(&Display::DisplayOnRqCentre,     this,_1) },
      { EWC_WIN_CURPOSGET,  bind(&Display::DisplayOnRqGetCurPos,  this,_1) },
      { EWC_WIN_CURPOSSET,  bind(&Display::DisplayOnRqSetCurPos,  this,_1) },
      { EWC_WIN_CURRESET,   bind(&Display::DisplayOnRqResetCurImg,this,_1) },
      { EWC_WIN_CURSET,     bind(&Display::DisplayOnRqSetCurImg,  this,_1) },
      { EWC_WIN_CURSETVIS,  bind(&Display::DisplayOnRqSetCurVis,  this,_1) },
      { EWC_WIN_FOCUS,      bind(&Display::DisplayOnRqFocus,      this,_1) },
      { EWC_WIN_LIMITS,     bind(&Display::DisplayOnRqSetLimits,  this,_1) },
      { EWC_WIN_MAXIMISE,   bind(&Display::DisplayOnRqMaximise,   this,_1) },
      { EWC_WIN_MINIMISE,   bind(&Display::DisplayOnRqMinimise,   this,_1) },
      { EWC_WIN_MONITOR,    bind(&Display::DisplayOnRqMonitor,    this,_1) },
      { EWC_WIN_MONITORS,   bind(&Display::DisplayOnRqMonitors,   this,_1) },
      { EWC_WIN_MOVE,       bind(&Display::DisplayOnRqMove,       this,_1) },
      { EWC_WIN_RESET,      bind(&Display::DisplayOnRqReset,      this,_1) },
      { EWC_WIN_RESIZE,     bind(&Display::DisplayOnRqResize,     this,_1) },
      { EWC_WIN_RESTORE,    bind(&Display::DisplayOnRqRestore,    this,_1) },
      { EWC_WIN_SETICON,    bind(&Display::DisplayOnRqSetIcons,   this,_1) },
      { EWC_WIN_SETLKMODS,  bind(&Display::DisplayOnRqSetLKMods,  this,_1) },
      { EWC_WIN_SETRAWMOUSE,bind(&Display::DisplayOnRqSetRawMouse,this,_1) },
      { EWC_WIN_SETSTKKEYS, bind(&Display::DisplayOnRqStickyKeys, this,_1) },
      { EWC_WIN_SETSTKMOUSE,bind(&Display::DisplayOnRqStickyMouse,this,_1) },
      { EWC_WIN_TOGGLEFS,   bind(&Display::DisplayOnRqToggleFS,   this,_1) },
    } },
    gfwmActive(nullptr),               // No monitor selected
    gfwrActive(nullptr),               // No video mode selected
    stMRequested(StdMaxSizeT),         // No monitor requested
    stVRequested(StdMaxSizeT),         // No video mode id requested
    abUnsuspend{ false },              // Not unsuspending engine thread
    dfWinScale{ 1.0f, 1.0f },          // Window scale initialised later
    fGamma(0),                         // Gamma initialised by CVars
    ciPosition{ GLFW_DONT_CARE },      // Window position
    sVersion{ GLFW_DONT_CARE,          // Context major version set by cvars
              GLFW_DONT_CARE },        // Context minor version set by cvars
    sDepth{ GLFW_DONT_CARE,            // Red bit depth set by cvars
            GLFW_DONT_CARE,            // Green bit depth set by cvars
            GLFW_DONT_CARE,            // Blue bit depth set by cvars
            GLFW_DONT_CARE },          // Alpha bit depth set by cvars
    iApi(GLFW_DONT_CARE),              // Api type set by cvars
    iProfile(GLFW_DONT_CARE),          // Profile type set by cvars
    iRobustness(GLFW_DONT_CARE),       // Context robustness set by cvars
    iRelease(GLFW_DONT_CARE),          // Context release behaviour set by cvar
    iSamples(GLFW_DONT_CARE),          // No anti-aliasing samples specified
    lrFocused{ "OnWinFocused" },       // Setup window focus LUA event
    lrMoved{ "OnWinMoved" },           // Setup window move LUA event
    lrResized{ "OnWinResize" },        // Setup window resize LUA event
    lrScaled{ "OnWinScale" },          // Setup window scale LUA event
    fsType(FST_STANDBY),               // Full-screen type
    fstStrings{{                       // DisplayInit full-screen type strings
      STR(FST_STANDBY),    STR(FST_WINDOW), STR(FST_EXCLUSIVE),
      STR(FST_BORDERLESS), STR(FST_NATIVE)
    }, "FST_UNKNOWN"}                  // End of full-screen type strings list
    /* -- No code ---------------------------------------------------------- */
    {}
  /* -- Destructor --------------------------------------------------------- */
  DTORHELPER(~Display, DisplayDeInit())
  /* -- Helper macro for boolean based CVars based on OS ----------- */ public:
#define CBCVARFLAG(n, f) CVarReturn n(const bool bState) \
    { FlagSetOrClear(f, bState); return ACCEPT; }
#define CBCVARFORCEFLAG(n, f, v) CVarReturn n(const bool) \
    { FlagSetOrClear(f, v); return ACCEPT; }
#define CBCVARRANGE(t,n,d,l,g) CVarReturn n(const t tParam) \
    { return CVarSimpleSetIntNLG(d, tParam, l, g); }
  /* -- Create boolean based cvar callbacks -------------------------------- */
  CBCVARFLAG(DisplayAutoFocusChanged, DF_AUTOFOCUS)
  CBCVARFLAG(DisplayAutoIconifyChanged, DF_AUTOICONIFY)
  CBCVARFLAG(DisplayBorderChanged, DF_BORDER)
  CBCVARFLAG(DisplayCloseableChanged, DF_CLOSEABLE)
  CBCVARFLAG(DisplayDoubleBufferChanged, DF_DOUBLEBUFFER)
  CBCVARFLAG(DisplayFloatingChanged, DF_FLOATING)
  CBCVARFLAG(DisplayFullScreenStateChanged, DF_FULLSCREEN)
  CBCVARFLAG(DisplayMinFocusChanged, DF_MINFOCUS)
  CBCVARFLAG(DisplaySRGBColourSpaceChanged, DF_SRGB)
  CBCVARFLAG(DisplaySetMaximisedMode, DF_MAXIMISED)
  CBCVARFLAG(DisplaySetWindowTransparency, DF_TRANSPARENT)
  CBCVARFLAG(DisplaySizableChanged, DF_SIZABLE)
  CBCVARRANGE(int, DisplayCtxMajorChanged, sVersion.iMajor, GLFW_DONT_CARE, 4)
  CBCVARRANGE(int, DisplayCtxMinorChanged, sVersion.iMinor, GLFW_DONT_CARE, 6)
  CBCVARRANGE(int, DisplayFsaaChanged, iSamples, GLFW_DONT_CARE, 8)
  CBCVARRANGE(int, DisplaySetAlphaBitDepth, sDepth.iAlpha, GLFW_DONT_CARE, 16)
  CBCVARRANGE(int, DisplaySetBlueBitDepth, sDepth.iBlue, GLFW_DONT_CARE, 16)
  CBCVARRANGE(int, DisplaySetGreenBitDepth, sDepth.iGreen, GLFW_DONT_CARE, 16)
  CBCVARRANGE(int, DisplaySetRedBitDepth, sDepth.iRed, GLFW_DONT_CARE, 16)
  CBCVARRANGE(GLfloat, DisplaySetMatrixHeight, dfMatrixReq.DimGetHeightRef(),
    200.0f, 16384.0f)
  CBCVARRANGE(GLfloat, DisplaySetMatrixWidth, dfMatrixReq.DimGetWidthRef(),
    320.0f, 16384.0f)
  CBCVARFLAG(DisplayHiDPIChanged, DF_HIDPI)
  /* ----------------------------------------------------------------------- */
#if defined(MACOS)                     // Compiling on MacOS?
  /* ----------------------------------------------------------------------- */
  CBCVARFORCEFLAG(DisplayForwardChanged, DF_FORWARD, true)
  CBCVARFLAG(DisplayGraphicsSwitchingChanged, DF_GASWITCH)
  CBCVARFORCEFLAG(DisplaySetGLDebugMode, DF_DEBUG, false)
  CBCVARFORCEFLAG(DisplaySetNoErrorsMode, DF_NOERRORS, false)
  CBCVARFORCEFLAG(DisplaySetStereoMode, DF_STEREO, false)
  /* ----------------------------------------------------------------------- */
#else                                  // Windows or Linux?
  /* ----------------------------------------------------------------------- */
  CBCVARFLAG(DisplayForwardChanged, DF_FORWARD)
  CBCVARFORCEFLAG(DisplayGraphicsSwitchingChanged, DF_GASWITCH, false)
  CBCVARFLAG(DisplaySetGLDebugMode, DF_DEBUG)
  CBCVARFLAG(DisplaySetNoErrorsMode, DF_NOERRORS)
  CBCVARFLAG(DisplaySetStereoMode, DF_STEREO)
  /* ----------------------------------------------------------------------- */
#endif                                 // End of OS conditions check
  /* -- Done with these macros --------------------------------------------- */
#undef CBCVARRANGE
#undef CBCVARFORCEFLAG
#undef CBCVARFLAG
  /* -- Set window width and height ---------------------------------------- */
  CVarReturn DisplayHeightChanged(const int iHeight)
    { DimSetHeight(iHeight); return ACCEPT; }
  CVarReturn DisplayWidthChanged(const int iWidth)
    { DimSetWidth(iWidth); return ACCEPT; }
  /* -- Set robustness ----------------------------------------------------- */
  CVarReturn DisplayRobustnessChanged(const size_t stIndex)
  { // Not supported on MacOS
#if defined(MACOS)
    static_cast<void>(stIndex); iRobustness = GLFW_NO_ROBUSTNESS;
#else
    // Possible values
    static const StdArray<const int,3> aValues{ GLFW_NO_RESET_NOTIFICATION,
      GLFW_LOSE_CONTEXT_ON_RESET, GLFW_NO_ROBUSTNESS };
    // Fail if invalid
    if(stIndex >= aValues.size()) return DENY;
    // Set the api
    iRobustness = aValues[stIndex];
#endif
    // Success
    return ACCEPT;
  }
  /* -- Set release behaviour ---------------------------------------------- */
  CVarReturn DisplayReleaseChanged(const size_t stIndex)
  { // Not supported on MacOS
#if defined(MACOS)
    static_cast<void>(stIndex); iRelease = GLFW_RELEASE_BEHAVIOR_NONE;
#else
    // Possible values
    static const StdArray<const int,3> aValues{ GLFW_ANY_RELEASE_BEHAVIOR,
      GLFW_RELEASE_BEHAVIOR_FLUSH, GLFW_RELEASE_BEHAVIOR_NONE };
    // Fail if invalid
    if(stIndex >= aValues.size()) return DENY;
    // Set the api
    iRelease = aValues[stIndex];
#endif
    // Success
    return ACCEPT;
  }
  /* -- Set api ------------------------------------------------------------ */
  CVarReturn DisplayApiChanged(const size_t stIndex)
  { // Possible values
    static const StdArray<const int,3> aValues
      { GLFW_OPENGL_API, GLFW_OPENGL_ES_API, GLFW_NO_API };
    // Fail if invalid
    if(stIndex >= aValues.size()) return DENY;
    // Set the api
    iApi = aValues[stIndex];
    // Success
    return ACCEPT;
  }
  /* -- Set profile -------------------------------------------------------- */
  CVarReturn DisplayProfileChanged(const size_t stIndex)
  { // Only core profile supported on MacOS
#if defined(MACOS)
    static_cast<void>(stIndex); iProfile = GLFW_OPENGL_CORE_PROFILE;
#else
    // Possible values
    static const StdArray<const int,3> aValues{ GLFW_OPENGL_CORE_PROFILE,
      GLFW_OPENGL_COMPAT_PROFILE, GLFW_OPENGL_ANY_PROFILE };
    // Fail if invalid
    if(stIndex >= aValues.size()) return DENY;
    // Set the api
    iProfile = aValues[stIndex];
#endif
    // Success
    return ACCEPT;
  }
  /* -- Set full-screen video mode cvar ------------------------------------ */
  CVarReturn DisplayFullScreenModeChanged(const int iVId)
  { // Return if invalid full-screen mode
    if(iVId < -2) return DENY;
    // Set video mode requested
    stVRequested = static_cast<size_t>(iVId);
    // Accepted
    return ACCEPT;
  }
  /* -- Set monitor number ------------------------------------------------- */
  CVarReturn DisplayMonitorChanged(const int iMId)
  { // Return if invalid full-screen mode
    if(iMId < -1) return DENY;
    // Set video mode requested
    stMRequested = static_cast<size_t>(iMId);
    // Accepted
    return ACCEPT;
  }
  /* -- Set window X position ---------------------------------------------- */
  CVarReturn DisplaySetXPosition(const int iNewX)
  { // Deny change request if an invalid value was sent
    CoordSetX(iNewX);
    // Apply window position if window is available
    if(cGlFW && cGlFW->WinIsAvailable()) DisplayRequestReposition();
    // Success
    return ACCEPT;
  }
  /* -- Set window Y position ---------------------------------------------- */
  CVarReturn DisplaySetYPosition(const int iNewY)
  { // Deny change request if an invalid value was sent
    CoordSetY(iNewY);
    // Apply window position if window is available
    if(cGlFW && cGlFW->WinIsAvailable()) DisplayRequestReposition();
    // Success
    return ACCEPT;
  }
  /* -- Set gamma ---------------------------------------------------------- */
  CVarReturn DisplayGammaChanged(const GLfloat fNewGamma)
  { // Deny change request if an invalid gamma value was sent
    if(!CVarToBoolReturn(CVarSimpleSetIntNLG(fGamma, fNewGamma, 0.25f, 4.00f)))
      return DENY;
    // Apply new gamma setting if window is available
    if(cGlFW && cGlFW->WinIsAvailable() && gfwmActive->Context())
      DisplayApplyGamma();
    // Success
    return ACCEPT;
  }
  /* -- Icon filenames changed (allow blank strings) ----------------------- */
  CVarReturn DisplaySetIcon(const StdStringView &ssvF, StdString&)
    { return BoolToCVarReturn(ssvF.empty() || DisplaySetIcon(ssvF)); }
};/* ----------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
