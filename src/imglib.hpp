/* == IMGLIB.HPP =========================================================== **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This module manages all the different image codecs we support in    ## **
** ## the engine.                                                         ## **
** ######################################################################### **
** ## To add a new codec is straight forward. You need to modify the      ## **
** ## following files in order to achieve this...                         ## **
** ## IMAGEDEF.HPP  = Add a 'IFMT_ID' and 'IL_FCE_ID' enum to the         ## **
** ##                 'ImageFormat' and the 'ImageFlags' table            ## **
** ##                 respectively.                                       ## **
** ## IMAGE.HPP     = Add a manual override condition to 'AsyncReady()'.  ## **
** ## LLIMAGE.HPP   = Add your 'IL_FCE_ID' value at 'LLRSKTBEGIN(Flags)'  ## **
** ##                 to expose the flag to LUA at sandbox startup.       ## **
** ## CONLIB.HPP    = Add the 'IL_FCE_ID' token to the 'images' console   ## **
** ##                 command output.                                     ## **
** ## CREDIT.HPP    = (If using an external library) Add a new 'CL_ID'    ## **
** ##                 enum to the 'CreditEnums' table and add the         ## **
** ##                 appropriate information to credit the library.      ## **
** ## SETUP.HPP     = (If using an external library) Add appropriate      ## **
** ##                 includes into their own C++ namespace.              ## **
** ## IFMT<EXT>.HPP = Add your 'Codec<EXT>' class into a new file using   ## **
** ##                 using the same layout as the other 'IFMT<EXT>.HPP'  ## **
** ##                 files deriving your class with 'ImageLib' and       ## **
** ##                 sending the proper information to the 'ImageLib'    ## **
** ##                 constructor.                                        ## **
** ## ENGINE.CPP    = Add your 'IFMT<EXT>.HPP' include here with the      ## **
** ##                 others.                                             ## **
** ## CORE.CPP      = Derive your 'private Codec<EXT>' class into the     ## **
** ##                 'Core' class to make sure it is created at startup. ## **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace IImageLib {                  // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace ICollector::P;         using namespace IDataFormat::P;
using namespace IDir::P;               using namespace IError::P;
using namespace IFileMap::P;           using namespace IFStream::P;
using namespace IGCHelper::P;          using namespace IImageDef::P;
using namespace IImageData::P;         using namespace IImageSlot::P;
using namespace ILog::P;               using namespace ILookupMap::P;
using namespace ILuaIdent::P;          using namespace ILuaLib::P;
using namespace IName::P;              using namespace ISerial::P;
using namespace IStd::P;               using namespace IString::P;
using namespace ISysUtil::P;           using namespace ITexDef::P;
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* -- Image libraries collector class as a vector for direct access -------- */
CTOR_BEGIN_CUSTCTR(ImageLibs, ImageLib, StdVector, CLHelperUnsafe,
  /* ----------------------------------------------------------------------- */
  using LumTexType = LookupMap<TextureType>; // Pixel format modes map
  const LumTexType lttFormatModes;     // Human readable
)/* ------------------------------------------------------------------------ */
/* -- Image libraries format object class ---------------------------------- */
CTOR_MEM_BEGIN_CSLAVE(ImageLibs, ImageLib, ICHelperUnsafe),
  /* -- Base classes ------------------------------------------------------- */
  public DataFormat<ImageData, ImageFormat, ImageSlot>
{ /* -- Constructor with loader function only ---------------------- */ public:
  explicit ImageLib(
    /* -- Required arguments ----------------------------------------------- */
    const ImageFormat ifNId,           // The IFMT_* id
    const StdStringView &ssvNName,     // The name of the codec
    const StdStringView &ssvNExt,      // The default extension for the codec
    const CbFuncDecoder &cfdNFunc      // Function to call when loading
    ): /* -- Initialisers -------------------------------------------------- */
    ICHelperImageLib{ cImageLibs,      // Register filter in filter list
      this },                          // Initialise filter parent
    SerialSlave{ ctParent.Serial() },  // Initialise identification number
    DataFormat{ ifNId, ssvNName, ssvNExt, cfdNFunc, ctParent.size() }
    /* -- No code ---------------------------------------------------------- */
    {}
  /* -- Constructor with saver function only ------------------------------- */
  explicit ImageLib(
    /* -- Required arguments ----------------------------------------------- */
    const ImageFormat ifNId,           // The IFMT_* id
    const StdStringView &ssvNName,     // The name of the codec
    const StdStringView &ssvNExt,      // The default extension for the codec
    const CbFuncEncoder &cfeNFunc      // Function to call when saving
    ): /* -- Initialisers -------------------------------------------------- */
    ICHelperImageLib{ cImageLibs,      // Register filter in filter list
      this },                          // Initialise filter parent
    SerialSlave{ ctParent.Serial() },  // Initialise identification number
    DataFormat{ ifNId, ssvNName, ssvNExt, cfeNFunc, ctParent.size() }
    /* -- No code ---------------------------------------------------------- */
    {}
  /* -- Constructor with both loader and saver functions ------------------- */
  explicit ImageLib(
    /* -- Required arguments ----------------------------------------------- */
    const ImageFormat ifNId,           // The IFMT_* id
    const StdStringView &ssvNName,     // The name of the codec
    const StdStringView &ssvNExt,      // The default extension for the codec
    const CbFuncDecoder &cfdNFunc,     // Function to call when loading
    const CbFuncEncoder &cfeNFunc      // Function to call when saving
    ): /* -- Initialisers -------------------------------------------------- */
    ICHelperImageLib{ cImageLibs,      // Register filter in filter list
      this },                          // Initialise filter parent
    SerialSlave{ ctParent.Serial() },  // Initialise identification number
    DataFormat{ ifNId, ssvNName, ssvNExt, cfdNFunc, cfeNFunc,
      ctParent.size() }
    /* -- No code ---------------------------------------------------------- */
    {}
};/* -- End of objects collector (reserve and set limit for formats) ------- */
CTOR_END(ImageLibs, ImageLib, IMAGELIB,
  reserve(IFMT_MAX); CollectorSetLimit(IFMT_MAX),,, lttFormatModes{{
  /* ----------------------------------------------------------------------- */
  IDMAPSTR(TT_NONE),                   IDMAPSTR(TT_BGR),
  IDMAPSTR(TT_BGRA),                   IDMAPSTR(TT_DXT1),
  IDMAPSTR(TT_DXT3),                   IDMAPSTR(TT_DXT5),
  IDMAPSTR(TT_GRAY),                   IDMAPSTR(TT_GRAYALPHA),
  IDMAPSTR(TT_RGB),                    IDMAPSTR(TT_RGBA),
  /* ----------------------------------------------------------------------- */
}, "TT_UNKNOWN"})                      // Unknown pixel format mode
/* -- Save a image using a specific type ----------------------------------- */
static void ImageLibSave(const ImageFormat ifId, const StdStringView &ssvFile,
  const ImageData &idData, const ImageSlot &isData)
{ // Get plugin class
  const ImageLib &ilRef = *cImageLibs->at(ifId);
  // Set filename with forced extension so we can delete it if it fails
  const StdString strFileNX{ StrAppend(ssvFile, '.', ilRef.GetExt()) };
  bool bCreated = false;
  // Capture exceptions
  try
  { // Create file on disk and report error if failed. Closed automatically
    // when leaving this scope. If there is an exception then the stream is
    // automatically closed
    if(FStream fsData{ strFileNX, FM_W_B })
    { // Created file
      bCreated = true;
      // Save the image and log the result if succeeded?
      if(ilRef.GetEncoder()(fsData, idData, isData))
      { // Log that we saved the image successfully and return
        cLog->LogInfoExSafe("Image saved '$' as $<$>! ($x$x$)",
          strFileNX, ilRef.GetExt(), ifId, isData.DimGetWidth(),
          isData.DimGetHeight(), idData.ImageDataGetBitsPerPixel());
        return;
      } // Could not detect format so throw error
      throw StdRunTimeError{ "Failed to save image!" };
    } // Failed to create file
    XCL("Failed to create file!", "File", strFileNX);
  } // Error occured. Error used as title
  catch(const StdException &eReason)
  { // Remove file if created
    if(bCreated) DirFileUnlink(strFileNX);
    // Throw an error with the specified reason
    XC(eReason,
      "Name", strFileNX, "FormatId", ifId, "Plugin", ilRef.GetName());
  }
}
/* -- Load a image using a specific type ----------------------------------- */
static void ImageLibLoad(const ImageFormat ifId, FileMap &fmData,
  ImageData &idData)
{ // Get plugin class
  const ImageLib &ilRef = *cImageLibs->at(ifId);
  // Capture exceptions
  try
  { // Load the image, log and return and if succeeded
    if(ilRef.GetDecoder()(fmData, idData))
      return cLog->LogInfoExSafe("Image loaded '$' directly as $<$>! ($x$x$)",
        fmData.NameGet(), ilRef.GetExt(), ifId, idData.DimGetWidth(),
        idData.DimGetHeight(), idData.ImageDataGetBitsPerPixel());
    // Could not detect format so throw error
    throw StdRunTimeError{ "Unable to load image!" };
  } // Error occured. Error used as title
  catch(const StdException &eReason)
  { // Throw an error with the specified reason
    XC(eReason,
      "Name",     fmData.NameGet(),     "Size",     fmData.MemSize(),
      "Position", fmData.FileMapTell(), "FormatId", ifId,
      "Plugin",   ilRef.GetName());
  }
}
/* -- Load a image and automatically detect type --------------------------- */
static void ImageLibLoad(FileMap &fmData, ImageData &idData)
{ // For each plugin registered
  for(const ImageLib*const ilPtr : *cImageLibs)
  { // Get reference to plugin
    const ImageLib &ilRef = *ilPtr;
    // Capture exceptions
    try
    { // Load the image, log and return if we loaded successfully
      if(ilRef.GetDecoder()(fmData, idData))
        return cLog->LogInfoExSafe("Image loaded '$' ($x$x$) as $!",
          fmData.NameGet(), idData.DimGetWidth(), idData.DimGetHeight(),
          idData.ImageDataGetBitsPerPixel(), ilRef.GetExt());
    } // Error occured. Error used as title
    catch(const StdException &eReason)
    { // Throw an error with the specified reason
      XC(eReason,
        "Name",     fmData.NameGet(),     "Size",   fmData.MemSize(),
        "Position", fmData.FileMapTell(), "Plugin", ilRef.GetName());
    } // Rewind stream position
    fmData.FileMapRewind();
    // Reset other members to try next filter
    idData.ImageDataResetAllData();
  } // Could not detect so throw error
  XC("Unable to determine image format!",
    "Name", fmData.NameGet(), "Size", fmData.MemSize());
}
/* -- Convert an texture type ID to readable name (texdef.hpp) ------------- */
static const StdStringView &ImageLibGetPixelFormat(const TextureType ttId)
  { return cImageLibs->lttFormatModes.LukMapGet(ttId); }
/* -- Swap pixels ---------------------------------------------------------- */
static int ImageLibSwapPixels(char*const cpSrc, const size_t stSrc,
  const size_t stPixel, const size_t stSwapA, const size_t stSwapB)
{ // Check parameters
  if(!stSrc) return 0;
  if(!cpSrc) return -1;
  if(stSwapA >= stPixel) return -2;
  if(stSwapB >= stPixel) return -3;
  if(stPixel >= stSrc) return -4;
  if(stSwapA == stSwapB) return -5;
  // Do swap the pixels
  for(size_t stPos = 0; stPos < stSrc; stPos += stPixel)
  { // Calculate source position and copy character at source
    const size_t stPosA = stPos + stSwapA;
    const char cByte = cpSrc[stPosA];
    // Calculate the destination position and do the swap
    const size_t stPosB = stPos + stSwapB;
    cpSrc[stPosA] = cpSrc[stPosB];
    cpSrc[stPosB] = cByte;
  } // Success
  return 0;
}
/* ------------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
