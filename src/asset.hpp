/* == ASSET.HPP ============================================================ **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This the file handles the .adb (7-zip) archives and the extraction  ## **
** ## and decompression of files.                                         ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace IAsset {                     // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace IArchive::P;           using namespace IASync::P;
using namespace ICodec::P;             using namespace ICommon::P;
using namespace ICollector::P;         using namespace ICVarDef::P;
using namespace IDir::P;               using namespace IError::P;
using namespace IEvtMain::P;           using namespace IFlags::P;
using namespace IGCHelper::P;          using namespace ILog::P;
using namespace ILuaIdent::P;          using namespace ILuaLib::P;
using namespace IMemory::P;            using namespace IName::P;
using namespace ISerial::P;            using namespace IStd::P;
using namespace IString::P;            using namespace ISysUtil::P;
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* -- Public typedefs ------------------------------------------------------ */
enum FSOverrideType : unsigned         // File system override flags
{ /* ----------------------------------------------------------------------- */
   FO_INTONLY,                         // [0] Internal archives only
   FO_EXTINT,                          // [1] External and then internal
   FO_INTEXT,                          // [2] Internal and then external
   FO_EXTONLY                          // [3] External files only
}; /* ---------------------------------------------------------------------- */
BUILD_FLAGS(unsigned, Asset,           // Asset loading flags
  /* -- Commands ----------------------------------------------------------- */
  CD_NONE              {AssetFlag[0]}, // Leave the file loaded as is?
  CD_DECODE            {AssetFlag[1]}, // Decode the specified block?
  CD_ENCODE_RAW        {AssetFlag[2]}, // Copy the specified block?
  CD_ENCODE_AES        {AssetFlag[3]}, // Encrypt the specified block?
  CD_ENCODE_ZLIB       {AssetFlag[4]}, // Deflate the specified block?
  CD_ENCODE_LZMA       {AssetFlag[5]}, // Compress the specified block?
  CD_ENCODE_ZLIBAES    {AssetFlag[6]}, // Deflate+encrypt specified block?
  CD_ENCODE_LZMAAES    {AssetFlag[7]}, // Compress+encrypt specified block?
  /* -- Options ------------------------------------------------------------ */
  CD_LEVEL_FASTEST    {AssetFlag[28]}, // Fastest compression (less mem)?
  CD_LEVEL_FAST       {AssetFlag[29]}, // Fast compression?
  CD_LEVEL_MODERATE   {AssetFlag[30]}, // Medium compression?
  CD_LEVEL_SLOW       {AssetFlag[31]}, // Good compression?
  CD_LEVEL_SLOWEST    {AssetFlag[32]}, // Maximum compression (more mem)?
  /* -- All options -------------------------------------------------------- */
  CD_MASK{ CD_DECODE | CD_ENCODE_RAW | CD_ENCODE_AES | CD_ENCODE_ZLIB |
           CD_ENCODE_LZMA | CD_ENCODE_ZLIBAES | CD_ENCODE_LZMAAES |
           CD_LEVEL_FASTEST | CD_LEVEL_FAST | CD_LEVEL_MODERATE |
           CD_LEVEL_SLOW | CD_LEVEL_SLOWEST }
);/* == Asset collector class for collector and custom variables =========== */
CTOR_BEGIN_ASYNC(Assets, Asset, CLHelperUnsafe,
/* -- Asset collector variables -------------------------------------------- */
FSOverrideType     fsotOverride;       // Allow load of external files
AtomicSizeT        astPipeBufSize;     // Pipe buffer size for execute
); /* ---------------------------------------------------------------------- */
/* -- Function to load a file locally -------------------------------------- */
template<class StrType>
  requires StdIsStrOrCStr<StrType>
static FileMap AssetLoadFromDisk(StrType &&strFile)
{ // Open it and sending full-load flag and if succeeded?
  if(FileMap fmFile{ StdForward<StrType>(strFile) })
  { // Put in the log that we loaded the file successfully
    cLog->LogDebugExSafe("Assets mapped resource '$'[$].",
      fmFile.NameGet(), fmFile.MemSize());
    // Return file class to caller
    return fmFile;
  } // Failed so throw exception
  else XCL("Failed to open local resource!",
         "File", fmFile.NameGet(), "Path", DirGetCWD());
}
/* -- Function to search local directory then archives for a file ---------- */
static FileMap AssetExtract(const StdStringView &ssvFile)
{ // Check the order in which we load
  switch(cAssets->fsotOverride)
  { // Internal files from archives only?
    case FO_INTONLY:
      // If no archives just error out
      if(cArchives->CollectorEmpty())
        XC("Failed to find resource in archives!", "File", ssvFile);
      // Load the file from archives
      if(FileMap fmFile{ ArchiveExtract(ssvFile) }) return fmFile;
      XCL("Failed to find resource in archives!",
        "File",     ssvFile,
        "Archives", ArchiveGetNames(),
        "Count",    cArchives->CollectorCount());
    // On disk files and then internal files from archives?
    case FO_EXTINT:
      // Load the file from disk if it exists try to load it
      if(DirLocalFileExists(ssvFile)) return AssetLoadFromDisk(ssvFile);
      // If no archives just error out
      if(cArchives->CollectorEmpty())
        XCL("Failed to find resource on disk or archives!", "File", ssvFile);
      // Load the file from archives
      if(FileMap fmFile{ ArchiveExtract(ssvFile) }) return fmFile;
      XCL("Failed to load resource on disk or archives!",
        "File",     ssvFile,          "Directory", DirGetCWD(),
        "Archives", ArchiveGetNames(), "Count",   cArchives->CollectorCount());
    // Internal files from archives and then on disk files?
    case FO_INTEXT:
      // If we have archives?
      if(cArchives->CollectorNotEmpty())
      { // Load the file from archives
        if(FileMap fmFile{ ArchiveExtract(ssvFile) }) return fmFile;
        // Load the file from disk if it exists try to load it
        if(DirLocalFileExists(ssvFile)) return AssetLoadFromDisk(ssvFile);
        XC("Failed to find resource in archives or on disk!",
          "File", ssvFile, "Directory", DirGetCWD());
      } // Load the file from disk if it exists try to load it
      if(DirLocalFileExists(ssvFile)) return AssetLoadFromDisk(ssvFile);
      XCL("Failed to load resource in archives or on disk!",
        "File",     ssvFile,          "Directory", DirGetCWD(),
        "Archives", ArchiveGetNames(), "Count", cArchives->CollectorCount());
    // On disk files only?
    case FO_EXTONLY:
      // Load the file from disk if it exists else throw and exception
      if(DirLocalFileExists(ssvFile)) return AssetLoadFromDisk(ssvFile);
      XC("Failed to find resource on disk!",
        "File", ssvFile, "Directory", DirGetCWD());
    // Anything else is a failure
    default: XC("No route to resource!", "File", ssvFile);
  }
}
/* == Asset object class =================================================== */
CTOR_MEM_BEGIN_ASYNC_CSLAVE(Assets, Asset, ICHelperUnsafe),
  /* -- Base classes ------------------------------------------------------- */
  public AsyncLoaderAsset,             // For loading assets off main thread
  public AssetFlags                    // Asset settings
{ /* -------------------------------------------------------------- */ private:
  void AssetSwap(Asset &aOther)
  { // Swap settings flags
    FlagSwap(aOther);
    MemSwap(aOther);
    LockSwap(aOther);
    CollectorSwapRegistration(aOther);
  }
  /* -- Perform decoding --------------------------------------------------- */
  template<class Codec>void AssetCodecExec(FileMap &fmData, size_t stLevel=0)
    { MemSwap(Block<Codec>{ fmData, stLevel }); }
  /* -- Perform decoding converting flags to compression level ------------- */
  template<class Codec>void AssetCodecExecEx(FileMap &fmData)
    { AssetCodecExec<Codec>(fmData,
        FlagIsSet(CD_LEVEL_FASTEST)  ? 1 : (FlagIsSet(CD_LEVEL_FAST) ? 3 :
       (FlagIsSet(CD_LEVEL_MODERATE) ? 5 : (FlagIsSet(CD_LEVEL_SLOW) ? 7 :
       (FlagIsSet(CD_LEVEL_SLOWEST)  ? 9 : 1))))); }
  /* -- Load asset from memory ------------------------------------- */ public:
  bool AsyncReady(FileMap &fmData)
  { // Guest wants data put into a raw magic block (no user flags)
    if(FlagIsSet(CD_ENCODE_RAW))
      AssetCodecExec<RAWEncoder>(fmData);
    // Guest wants data encrypted into a magic block (no user flags)
    else if(FlagIsSet(CD_ENCODE_AES))
      AssetCodecExec<AESEncoder>(fmData);
    // Guest wants data deflated into a magic block
    else if(FlagIsSet(CD_ENCODE_ZLIB))
      AssetCodecExecEx<ZLIBEncoder>(fmData);
    // Guest wants data encrypted and deflated into a magic block
    else if(FlagIsSet(CD_ENCODE_ZLIBAES))
      AssetCodecExecEx<AESZLIBEncoder>(fmData);
    // Guest wants data compressed into a magic block
    else if(FlagIsSet(CD_ENCODE_LZMA))
      AssetCodecExecEx<LZMAEncoder>(fmData);
    // Guest wants data encrypted and compressed into a magic block
    else if(FlagIsSet(CD_ENCODE_LZMAAES))
      AssetCodecExecEx<AESLZMAEncoder>(fmData);
    // Guest wants data decoded from a magic block (no user flags)
    else if(FlagIsSet(CD_DECODE))
      AssetCodecExec<CoDecoder>(fmData);
    // Guest wants data untouched? Fully load the data and return don't free
    else MemSwap(fmData.FileMapDecouple());
    // Do not free memory
    return false;
  }
  /* -- Load asset from asset asynchronously ------------------------------- */
  void AssetInitAsyncAsset(lua_State*const lS, const StdStringView &ssvName,
    const AssetFlagsConst &afcFlags, Asset &aCref)
  { // Prepare user flags
    FlagSet(afcFlags);
    // Dispatch the event
    AsyncInitArray(lS, ssvName, "assetdata", aCref);
  }
  /* -- Load asset from file asynchronously -------------------------------- */
  void AssetInitAsyncFile(lua_State*const lS, const StdStringView &ssvFile,
    const AssetFlagsConst &afcFlags)
  { // Prepare user flags
    FlagSet(afcFlags);
    // Load asset from file asynchronously
    AsyncInitFile(lS, ssvFile, "assetfile");
  }
  /* -- Load asset from command-line --------------------------------------- */
  void AssetInitAsyncCmdLine(lua_State*const lS,
    const StdStringView &ssvCmdLine, const AssetFlagsConst &afcFlags)
  { // Prepare user flags
    FlagSet(afcFlags);
    // Nothing to send to 'stdin'
    Memory mbBlank;
    // Dispatch the request asynchronously
    AsyncInitCmdLine(lS, ssvCmdLine, "assetexec", mbBlank);
  }
  /* -- Load asset from command-line --------------------------------------- */
  void AssetInitAsyncCmdLineEx(lua_State*const lS,
    const StdStringView &ssvCmdLine, const AssetFlagsConst &afcFlags,
    Asset &aStdIn)
  { // Prepare user flags
    FlagSet(afcFlags);
    // Load asset from file asynchronously
    AsyncInitCmdLine(lS, ssvCmdLine, "assetexecex", aStdIn);
  }
  /* -- Init from file ----------------------------------------------------- */
  template<class StrType>
    requires StdIsStrOrCStr<StrType>
  void AssetInitFile(StrType &&strFile, const AssetFlagsConst &afcFlags)
  { // Set load flags
    FlagSet(afcFlags);
    // Load file normally
    SyncInitFileSafe(StdForward<StrType>(strFile), "assetfile");
  }
  /* -- Init from file ----------------------------------------------------- */
  template<class StrType>
    requires StdIsStrOrCStr<StrType>
  void AssetInitPtr(StrType &&strName, const AssetFlagsConst &afcFlags,
    size_t stNSize, const char*const cpNPtr)
  { // Prepare flags
    FlagSet(afcFlags);
    // Copy the memory
    Memory mData{ stNSize, cpNPtr };
    // Do the initialisation
    SyncInitArray(StdForward<StrType>(strName), "assetptr", mData);
  }
  /* -- Init from asset ---------------------------------------------------- */
  template<class StrType>
    requires StdIsStrOrCStr<StrType>
  void AssetInitAsset(StrType &&strName, const AssetFlagsConst &afcFlags,
    const Asset &aData)
  { AssetInitPtr(StdForward<StrType>(strName), afcFlags, aData.MemSize(),
      aData.MemPtr<char>()); }
  /* -- Init duplicate asset ----------------------------------------------- */
  void AssetInitDuplicate(const Asset &aCref)
  { // Copy name of asset
    NameSet(aCref.NameGet());
    // Copy flags
    FlagSet(aCref.FlagGet());
    // Then copy the memory over
    MemInitCopy(aCref);
    // Register the object in asset collector list
    CollectorRegister();
  }
  /* -- Init blank asset --------------------------------------------------- */
  void AssetInitBlank(const StdStringView &ssvName, const size_t stBytes)
  { // Set name of memory
    NameSet(ssvName);
    // Allocate the memory and fill it
    MemInitSafe(stBytes);
    // Register the object in asset collector list
    CollectorRegister();
  }
  /* -- Init from string --------------------------------------------------- */
  template<class StrType>
    requires StdIsStrOrCStr<StrType>
  void AssetInitArray(StrType &&strName, Asset &aRef,
    const AssetFlagsConst &afcFlags)
  { // Set load flags
    FlagSet(afcFlags);
    // Set filename and flags
    SyncInitArray(StdForward<StrType>(strName), "assetarray", aRef);
  }
  /* -- Move assignment ---------------------------------------------------- */
  Asset& operator=(Asset &&aOther) { AssetSwap(aOther); return *this; }
  /* -- Move constructor --------------------------------------------------- */
  Asset(Asset &&aOther) : Asset() { AssetSwap(aOther); }
  /* -- For loading via LUA ------------------------------------------------ */
  Asset() :
    /* -- Initialisers ----------------------------------------------------- */
    ICHelperAsset{ cAssets },          // Initially unregistered
    SerialSlave{ ctParent.Serial() },  // Initialise identification number
    AsyncLoaderAsset{ this,            // Initialise async class with this
      EMC_MP_ASSET },                  // ...and the event id for it.
    AssetFlags{ CD_NONE }              // Np asset load flags initially
    /* -- No code ---------------------------------------------------------- */
    {}
  /* -- Destructor --------------------------------------------------------- */
  DTORHELPER(~Asset, AsyncCancel())
};/* ======================================================================= */
CTOR_END_ASYNC_NOFUNCS(Assets, Asset, ASSET, ASSET, fsotOverride(FO_EXTONLY));
/* -- Class to help enumerate files ---------------------------------------- */
struct AssetList :
  /* -- Dependents --------------------------------------------------------- */
  public StrSet                        // Sorted storage for filenames
{ /* -- Direct access using class variable name which returns if !empty ---- */
  operator bool() const { return !empty(); }
  /* -- Cast down to StrSet ------------------------------------------------ */
  StrSet &ToStrSet() { return *this; }
  /* -- Return files in directories ---------------------------------------- */
  AssetList(const StdString &ssvDir, const bool bOnlyDirs) :
    /* -- Initialisers ----------------------------------------------------- */
    StrSet{ bOnlyDirs ? StdMove(Dir{ ssvDir }.DirsToSet()) :
                        StdMove(Dir{ ssvDir }.FilesToSet()) }
    /* -- Add archive files to list ---------------------------------------- */
    { ArchiveEnumerate(ssvDir, cCommon->CommonBlankStr(), bOnlyDirs, *this); }
  /* -- Return files in directories with extension matching ---------------- */
  AssetList(const StdStringView &ssvDir, const StdStringView &ssvExt,
    const bool bOnlyDirs) :
    /* -- Initialisers ----------------------------------------------------- */
    StrSet{ bOnlyDirs ? StdMove(Dir{ ssvDir, ssvExt }.DirsToSet()) :
                        StdMove(Dir{ ssvDir, ssvExt }.FilesToSet()) }
    /* -- Add archive files to list ---------------------------------------- */
    { ArchiveEnumerate(ssvDir, ssvExt, bOnlyDirs, *this); }
};/* ----------------------------------------------------------------------- */
/* -- Look if a file exists ------------------------------------------------ */
static bool AssetExists(const StdStringView &ssvFile)
  { return DirLocalFileExists(ssvFile) || ArchiveFileExists(ssvFile); }
/* -- Allow external file access ------------------------------------------- */
static CVarReturn AssetSetFSOverride(const FSOverrideType fsState)
  { return CVarSimpleSetInt(cAssets->fsotOverride, fsState); }
/* -- Set pipe buffer size ------------------------------------------------- */
static CVarReturn AssetSetPipeBufferSize(const size_t stSize)
  { return CVarSimpleSetIntNLG(cAssets->astPipeBufSize, stSize, 1UL, 4096UL); }
/* -- Set pipe buffer size ------------------------------------------------- */
static size_t AssetGetPipeBufferSize() { return cAssets->astPipeBufSize; }
/* ------------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
