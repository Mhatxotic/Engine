/* == PALETTE.HPP ========================================================== **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This module handles palette handling and updating                   ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace IPalette {                   // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace ICollector::P;         using namespace IColour::P;
using namespace IError::P;             using namespace IGCHelper::P;
using namespace IImage::P;             using namespace IImageDef::P;
using namespace IImageSlot::P;         using namespace ILog::P;
using namespace ILuaIdent::P;          using namespace ILuaLib::P;
using namespace IName::P;              using namespace ISerial::P;
using namespace IShaders::P;           using namespace IStd::P;
using namespace ITexDef::P;            using namespace IUtil::P;
using namespace LOgl::Types;
/* ------------------------------------------------------------------------- */
using PalData = StdArray<Colour, 256>; // Palette data
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* ------------------------------------------------------------------------- */
class Pal :                            // Members initially public
  /* -- Base classes ------------------------------------------------------- */
  public PalData                       // Palette data class
{ /* -- Private typedefs --------------------------------------------------- */
  using PalDataRevIt   = PalData::reverse_iterator; // Reverse iterator
  using PalDataIt      = PalData::iterator;         // Forward iterator
  using PalDataConstIt = PalData::const_iterator;   // Const forward iterator
  /* -- Get PalData ------------------------------------------------ */ public:
  const Colour &PaletteGetSlot(const size_t stSlot) const
    { return (*this)[stSlot]; }
  Colour &PaletteGetSlot(const size_t stSlot) { return (*this)[stSlot]; }
  /* -- Commit palette ----------------------------------------------------- */
  void PaletteCommit() const
    { cShaderCore->sh2D8Pal.UpdatePalette(size(),
        reinterpret_cast<const GLfloat*>(data())); }
  /* -- Set palette entry -------------------------------------------------- */
  void PaletteSetRGBA(const size_t stPos, const GLfloat glfRed,
    const GLfloat glfGreen, const GLfloat glfBlue, const GLfloat glfAlpha)
  { PaletteGetSlot(stPos) = { glfRed, glfGreen, glfBlue, glfAlpha }; }
  /* -- Set palette entry as integer --------------------------------------- */
  void PaletteSetRGBAInt(const size_t stPos, const unsigned uRed,
    const unsigned uGreen, const unsigned uBlue, const unsigned uAlpha)
  { PaletteGetSlot(stPos) = { uRed, uGreen, uBlue, uAlpha }; }
  /* -- Get red palette entry ---------------------------------------------- */
  GLfloat PaletteGetRed(const size_t stPos) const
    { return PaletteGetSlot(stPos).ColourGetRed(); }
  unsigned PaletteGetRedInt(const size_t stPos) const
    { return UtilDenormalise<unsigned>(PaletteGetRed(stPos)); }
  /* -- Get green palette entry -------------------------------------------- */
  GLfloat PaletteGetGreen(const size_t stPos) const
    { return PaletteGetSlot(stPos).ColourGetGreen(); }
  unsigned PaletteGetGreenInt(const size_t stPos) const
    { return UtilDenormalise<unsigned>(PaletteGetGreen(stPos)); }
  /* -- Get green palette entry -------------------------------------------- */
  GLfloat PaletteGetBlue(const size_t stPos) const
    { return PaletteGetSlot(stPos).ColourGetBlue(); }
  unsigned PaletteGetBlueInt(const size_t stPos) const
    { return UtilDenormalise<unsigned>(PaletteGetBlue(stPos)); }
  /* -- Get alpha palette entry -------------------------------------------- */
  GLfloat PaletteGetAlpha(const size_t stPos) const
    { return PaletteGetSlot(stPos).ColourGetAlpha(); }
  unsigned PaletteGetAlphaInt(const size_t stPos) const
    { return UtilDenormalise<unsigned>(PaletteGetAlpha(stPos)); }
  /* -- Set red palette entry ---------------------------------------------- */
  void PaletteSetRed(const size_t stPos, const GLfloat glfRed)
    { PaletteGetSlot(stPos).ColourSetRed(glfRed); }
  void PaletteSetRedInt(const size_t stPos, const unsigned uRed)
    { PaletteGetSlot(stPos).ColourSetRedInt(uRed); }
  /* -- Set green palette entry -------------------------------------------- */
  void PaletteSetGreen(const size_t stPos, const GLfloat glfGreen)
    { PaletteGetSlot(stPos).ColourSetGreen(glfGreen); }
  void PaletteSetGreenInt(const size_t stPos, const unsigned uGreen)
    { PaletteGetSlot(stPos).ColourSetGreenInt(uGreen); }
  /* -- Set blue palette entry --------------------------------------------- */
  void PaletteSetBlue(const size_t stPos, const GLfloat glfBlue)
    { PaletteGetSlot(stPos).ColourSetBlue(glfBlue); }
  void PaletteSetBlueInt(const size_t stPos, const unsigned uBlue)
    { PaletteGetSlot(stPos).ColourSetBlueInt(uBlue); }
  /* -- Set alpha palette entry -------------------------------------------- */
  void PaletteSetAlpha(const size_t stPos, const GLfloat glfAlpha)
    { PaletteGetSlot(stPos).ColourSetAlpha(glfAlpha); }
  void PaletteSetAlphaInt(const size_t stPos, const unsigned uAlpha)
    { PaletteGetSlot(stPos).ColourSetAlphaInt(uAlpha); }
  /* -- Size as signed size_t --------------------------------------------- */
  ssize_t PaletteSize() const { return static_cast<ssize_t>(size()); }
  ssize_t PaletteSizeM1() const { return PaletteSize() - 1; }
  ssize_t PaletteSizeN() const { return -PaletteSize(); }
  /* -- Shift limited palette entries backwards ---------------------------- */
  void PaletteShiftBck(const ssize_t stBegin, const ssize_t stEnd,
    const ssize_t stRot)
  { // Get starting position and rotate backwards
    const PalDataRevIt pdriStart{ rbegin() + (PaletteSizeM1() - stEnd) };
    StdRotate(seq, pdriStart, pdriStart + stRot,
      rbegin() + (PaletteSize() - stBegin));
  }
  /* -- Shift limited palette entries forwards ----------------------------- */
  void PaletteShiftFwd(const ssize_t stBegin, const ssize_t stEnd,
    const ssize_t stRot)
  { // Get starting position and rotate forwards
    const PalDataIt pdiStart{ begin() + stBegin };
    StdRotate(seq, pdiStart, pdiStart + stRot, begin() + stEnd + 1);
  }
  /* -- Shift palette entries backwards or forwards ------------------------ */
  void PaletteShift(const ssize_t stBegin, const ssize_t stLimit,
    const ssize_t stRot)
  { // Shift backwards?
    if(stRot < 0) PaletteShiftBck(stBegin, stLimit, -stRot);
    // Shift forwards?
    else if(stRot > 0) PaletteShiftFwd(stBegin, stLimit, stRot);
  }
  /* -- Copy a from other palette ------------------------------------------ */
  void PaletteCopy(const size_t stDstPos, const PalData &pdSrc,
    const size_t stSrcPos, const size_t stSrcCount)
  { // Get source data position and then copy it to output
    const PalDataConstIt pdciIt
      { StdNext(pdSrc.cbegin(), static_cast<ssize_t>(stSrcPos)) };
    StdCopy(par_unseq, pdciIt,
      StdNext(pdciIt + static_cast<ssize_t>(stSrcCount)),
      StdNext(begin() + static_cast<ssize_t>(stDstPos)));
  }
  /* -- Fill with specified value ------------------------------------------ */
  void PaletteFill(const size_t stIndex, const size_t stCount,
    const GLfloat glfRed = 0.0f, const GLfloat glfGreen = 0.0f,
    const GLfloat glfBlue = 0.0f, const GLfloat glfAlpha = 0.0f)
  { // Get start and fill in the array
    const PalDataIt pdiStart
      { StdNext(begin(), static_cast<ssize_t>(stIndex)) };
    StdFill(par_unseq, pdiStart,
      StdNext(pdiStart, static_cast<ssize_t>(stCount)),
      Colour{ glfRed, glfGreen, glfBlue, glfAlpha });
  }
  /* -- Copy constructor from other palette data --------------------------- */
  explicit Pal(const PalData &pdOther) :
    /* -- Initialisers ----------------------------------------------------- */
    PalData{ pdOther }                 // Copy palette data
    /* -- No code ---------------------------------------------------------- */
    {}
  /* -- Default constructor that does nothing ------------------------------ */
  Pal() = default;
};/* -- Init collector with default palette array -------------------------- */
CTOR_BEGIN(Palettes, Palette, CLHelperUnsafe, const Pal palDefault;)
/* ------------------------------------------------------------------------- */
CTOR_MEM_BEGIN_CSLAVE(Palettes, Palette, ICHelperUnsafe),
  /* -- Base classes ------------------------------------------------------- */
  public Pal                           // Base Palette class
{ /* -- Init name only --------------------------------------------- */ public:
  void PaletteInit(const StdStringView &ssvName) { NameSet(ssvName); }
  /* -- Init name and data from another palette ---------------------------- */
  void PaletteInit(const StdStringView &ssvName, const Pal &palOther)
    { PaletteInit(ssvName); Pal::operator=(palOther); }
  /* -- Load palette from image -------------------------------------------- */
  void PaletteInit(const StdStringView &ssvName, const Image &imOther)
  { // Set name from image
    NameSet(ssvName);
    // Throw error if image doesn't have a palette
    if(imOther.ImageDataIsNotPalette())
      XC("Image does not have a palette!",
        "Palette", ssvName, "Image", imOther.NameGet());
    // Must have two images
    if(imOther.ImageDataGetSlotCount() != 2)
      XC("Image must must have two slots!",
        "Palette", ssvName, "Image", imOther.NameGet(),
        "Slots",   imOther.ImageDataGetSlotCount());
    // Get last item
    const ImageSlot &isPalette = imOther.ImageDataGetSlots().back();
    // Dimensions must be valid
    if(isPalette.DimIsNotWidthSet() || isPalette.DimGetWidth() > size())
      XC("Image palette has invalid count!",
        "Palette", ssvName,                 "Image",   imOther.NameGet(),
        "Actual",  isPalette.DimGetWidth(), "Maximum", size());
    // Make sure palette entries are the same depth
    if(isPalette.DimGetHeight() != BY_RGB)
      XC("Image palette has invalid byte count!",
        "Palette", ssvName,                  "Image",    imOther.NameGet(),
        "Actual",  isPalette.DimGetHeight(), "Required", BY_RGB);
    // Step through our palette and set values to zero
    for(size_t stIndex = 0; stIndex < isPalette.DimGetWidth(); ++stIndex)
    { // Calculate position and set the new value
      const size_t stPos = stIndex * BY_RGB;
      PaletteGetSlot(stIndex) = {
        isPalette.MemReadInt<uint8_t>(stPos + sizeof(uint16_t)),
        isPalette.MemReadInt<uint8_t>(stPos + sizeof(uint8_t)),
        isPalette.MemReadInt<uint8_t>(stPos)
      };
    } // Fill the rest of the entries if we need to
    PaletteFill(isPalette.DimGetWidth(), size() - isPalette.DimGetWidth());
  }
  /* -- Default constructor ------------------------------------------------ */
  Palette() :
    /* -- Initialisers ----------------------------------------------------- */
    ICHelperPalette{ cPalettes, this },// Register the object in collector
    SerialSlave{ ctParent.Serial() }   // Initialise identification number
    /* -- No code ---------------------------------------------------------- */
    {}
};/* ----------------------------------------------------------------------- */
CTOR_END(Palettes, Palette, PALETTE,,,,palDefault{{{ // Init default pal to VGA
/* -- 0-15 ----------------------------------------------------------------- */
{.0f,.0f,.0f,.0f}, {   0,   2, 170 }, {  20, 170,   0 }, {   0, 170, 170 },
{ 170,   0,   3 }, { 170,   0, 170 }, { 170,  85,   0 }, { 170, 170, 170 },
{  85,  85,  85 }, {  85,  85, 255 }, {  85, 255,  85 }, {  85, 255, 255 },
{ 255,  85,  85 }, { 255,  85, 255 }, { 255, 255,  85 }, { 255, 255, 255 },
/* -- 16-31 ---------------------------------------------------------------- */
{   0,   0,   0 }, {  16,  16,  16 }, {  32,  32,  32 }, {  53,  53,  53 },
{  69,  69,  69 }, {  85,  85,  85 }, { 101, 101, 101 }, { 117, 117, 117 },
{ 138, 138, 138 }, { 154, 154, 154 }, { 170, 170, 170 }, { 186, 186, 186 },
{ 202, 202, 202 }, { 223, 223, 223 }, { 239, 239, 239 }, { 255, 255, 255 },
/* -- 32-47 ---------------------------------------------------------------- */
{   0,   4, 255 }, {  65,   4, 255 }, { 130,   3, 255 }, { 190,   2, 255 },
{ 253,   0, 255 }, { 254,   0, 190 }, { 255,   0, 130 }, { 255,   0,  65 },
{ 255,   0,   8 }, { 255,  65,   5 }, { 255, 130,   0 }, { 255, 190,   0 },
{ 255, 255,   0 }, { 190, 255,   0 }, { 130, 255,   0 }, {  65, 255,   1 },
/* -- 48-63 ---------------------------------------------------------------- */
{  36, 255,   0 }, {  34, 255,  66 }, {  29, 255, 130 }, {  18, 255, 190 },
{   0, 255, 255 }, {   0, 190, 255 }, {   1, 130, 255 }, {   0,  65, 255 },
{ 130, 130, 255 }, { 158, 130, 255 }, { 190, 130, 255 }, { 223, 130, 255 },
{ 253, 130, 255 }, { 254, 130, 223 }, { 255, 130, 190 }, { 255, 130, 158 },
/* -- 64-79 ---------------------------------------------------------------- */
{ 255, 130, 130 }, { 255, 158, 130 }, { 255, 190, 130 }, { 255, 223, 130 },
{ 255, 255, 130 }, { 223, 255, 130 }, { 190, 255, 130 }, { 158, 255, 130 },
{ 130, 255, 130 }, { 130, 255, 158 }, { 130, 255, 190 }, { 130, 255, 223 },
{ 130, 255, 255 }, { 130, 223, 255 }, { 130, 190, 255 }, { 130, 158, 255 },
/* -- 80-95 ---------------------------------------------------------------- */
{ 186, 186, 255 }, { 202, 186, 255 }, { 223, 186, 255 }, { 239, 186, 255 },
{ 254, 186, 255 }, { 254, 186, 239 }, { 255, 186, 223 }, { 255, 186, 202 },
{ 255, 186, 186 }, { 255, 202, 186 }, { 255, 223, 186 }, { 255, 239, 186 },
{ 255, 255, 186 }, { 239, 255, 186 }, { 223, 255, 186 }, { 202, 255, 187 },
/* -- 96-111 --------------------------------------------------------------- */
{ 186, 255, 186 }, { 186, 255, 202 }, { 186, 255, 223 }, { 186, 255, 239 },
{ 186, 255, 255 }, { 186, 239, 255 }, { 186, 223, 255 }, { 186, 202, 255 },
{   1,   1, 113 }, {  28,   1, 113 }, {  57,   1, 113 }, {  85,   0, 113 },
{ 113,   0, 113 }, { 113,   0,  85 }, { 113,   0,  57 }, { 113,   0,  28 },
/* -- 112-127 -------------------------------------------------------------- */
{ 113,   0,   1 }, { 113,  28,   1 }, { 113,  57,   0 }, { 113,  85,   0 },
{ 113, 113,   0 }, {  85, 113,   0 }, {  57, 113,   0 }, {  28, 113,   0 },
{   9, 113,   0 }, {   9, 113,  28 }, {   6, 113,  57 }, {   3, 113,  85 },
{   0, 113, 113 }, {   0,  85, 113 }, {   0,  57, 113 }, {   0,  28, 113 },
/* -- 128-143 -------------------------------------------------------------- */
{  57,  57, 113 }, {  69,  57, 113 }, {  85,  57, 113 }, {  97,  57, 113 },
{ 113,  57, 113 }, { 113,  57,  97 }, { 113,  57,  85 }, { 113,  57,  69 },
{ 113,  57,  57 }, { 113,  69,  57 }, { 113,  85,  57 }, { 113,  97,  57 },
{ 113, 113, 57 },  {  97, 113,  57 }, {  85, 113,  57 }, {  69, 113,  58 },
/* -- 144-159 -------------------------------------------------------------- */
{  57, 113,  57 }, {  57, 113,  69 }, {  57, 113,  85 }, {  57, 113,  97 },
{  57, 113, 113 }, {  57,  97, 113 }, {  57,  85, 113 }, {  57,  69, 114 },
{  81,  81, 113 }, {  89,  81, 113 }, {  97,  81, 113 }, { 105,  81, 113 },
{ 113,  81, 113 }, { 113,  81, 105 }, { 113,  81,  97 }, { 113,  81,  89 },
/* -- 160-175 -------------------------------------------------------------- */
{ 113,  81,  81 }, { 113,  89,  81 }, { 113,  97,  81 }, { 113, 105,  81 },
{ 113, 113,  81 }, { 105, 113,  81 }, {  97, 113,  81 }, {  89, 113,  81 },
{  81, 113,  81 }, {  81, 113,  90 }, {  81, 113,  97 }, {  81, 113, 105 },
{  81, 113, 113 }, {  81, 105, 113 }, {  81,  97, 113 }, {  81,  89, 113 },
/* -- 176-191 -------------------------------------------------------------- */
{   0,   0,  66 }, {  17,   0,  65 }, {  32,   0,  65 }, {  49,   0,  65 },
{  65,   0,  65 }, {  65,   0,  50 }, {  65,   0,  32 }, {  65,   0,  16 },
{  65,   0,   0 }, {  65,  16,   0 }, {  65,  32,   0 }, {  65,  49,   0 },
{  65,  65,   0 }, {  49,  65,   0 }, {  32,  65,   0 }, {  16,  65,   0 },
/* -- 192-207 -------------------------------------------------------------- */
{   3,  65,   0 }, {   3,  65,  16 }, {   2,  65,  32 }, {   1,  65,  49 },
{   0,  65,  65 }, {   0,  49,  65 }, {   0,  32,  65 }, {   0,  16,  65 },
{  32,  32,  65 }, {  40,  32,  65 }, {  49,  32,  65 }, {  57,  32,  65 },
{  65,  32,  65 }, {  65,  32,  57 }, {  65,  32,  49 }, {  65,  32,  40 },
/* -- 208-223 -------------------------------------------------------------- */
{  65,  32,  32 }, {  65,  40,  32 }, {  65,  49,  32 }, {  65,  57,  33 },
{  65,  65,  32 }, {  57,  65,  32 }, {  49,  65,  32 }, {  40,  65,  32 },
{  32,  65,  32 }, {  32,  65,  40 }, {  32,  65,  49 }, {  32,  65,  57 },
{  32,  65,  65 }, {  32,  57,  65 }, {  32,  49,  65 }, {  32,  40,  65 },
/* -- 224-239 -------------------------------------------------------------- */
{  45,  45,  65 }, {  49,  45,  65 }, {  53,  45,  65 }, {  61,  45,  65 },
{  65,  45,  65 }, {  65,  45,  61 }, {  65,  45,  53 }, {  65,  45,  49 },
{  65,  45,  45 }, {  65,  49,  45 }, {  65,  53,  45 }, {  65,  61,  45 },
{  65,  65,  45 }, {  61,  65,  45 }, {  53,  65,  45 }, {  49,  65,  45 },
/* -- 240-255 -------------------------------------------------------------- */
{  45,  65,  45 }, {  45,  65,  49 }, {  45,  65,  53 }, {  45,  65,  61 },
{  45,  65,  65 }, {  45,  61,  65 }, {  45,  53,  65 }, {  45,  49,  65 },
{   0,   0,   0 }, {   0,   0,   0 }, {   0,   0,   0 }, {   0,   0,   0 },
{   0,   0,   0 }, {   0,   0,   0 }, {   0,   0,   0 }, {   0,   0,   0 }
}}})/* --------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
