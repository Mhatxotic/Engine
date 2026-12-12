/* == CONDEF.HPP =========================================================== **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This module defines console definitions before the console is       ## **
** ## created.                                                            ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace IConDef {                    // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace IStd::P;
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* -- Colour palette ------------------------------------------------------- */
enum ConColour : size_t                // Try to match with SysCon colours
{ /* ----------------------------------------------------------------------- */
  COLOUR_BLACK   /* 00 */, COLOUR_BLUE     /* 01 */, COLOUR_GREEN  /* 02 */,
  COLOUR_CYAN    /* 03 */, COLOUR_RED      /* 04 */, COLOUR_GRAY   /* 05 */,
  COLOUR_MAGENTA /* 06 */, COLOUR_BROWN    /* 07 */, COLOUR_LGRAY  /* 08 */,
  COLOUR_LBLUE   /* 09 */, COLOUR_LGREEN   /* 10 */, COLOUR_LCYAN  /* 11 */,
  COLOUR_LRED    /* 12 */, COLOUR_LMAGENTA /* 13 */, COLOUR_YELLOW /* 14 */,
  COLOUR_WHITE   /* 15 */, COLOUR_MAX      /* 16 */
};/* ----------------------------------------------------------------------- */
/* -- Colour palette to RGB lookup ----------------------------------------- */
static unsigned ConColourToRGB(const ConColour ccIndex)
{ // The conversion of index to colour 0x[II][RR][GG][BB]. The 'II' means that
  // if it is zero (0) then the value is perceived as normal intensity, else if
  // the value is one (1) then bright intensity.
  using ConPalette = StdArray<unsigned, COLOUR_MAX>;
  static const ConPalette cpaNDXtoRGB{
    0x00010101 /* 00=COLOUR_BLACK   */, 0x0000008b /* 01=COLOUR_BLUE     */,
    0x00008b00 /* 02=COLOUR_GREEN   */, 0x00a0b0b0 /* 03=COLOUR_CYAN     */,
    0x008b0000 /* 04=COLOUR_RED     */, 0x00808080 /* 05=COLOUR_GRAY     */,
    0x008b008b /* 06=COLOUR_MAGENTA */, 0x00a52a2a /* 07=COLOUR_BROWN    */,
    0x01c0c0c0 /* 08=COLOUR_LGRAY   */, 0x018da8c6 /* 09=COLOUR_LBLUE    */,
    0x0190ee90 /* 10=COLOUR_LGREEN  */, 0x01c0dddd /* 11=COLOUR_LCYAN    */,
    0x01ff4b4b /* 12=COLOUR_LRED    */, 0x01e78be7 /* 13=COLOUR_LMAGENTA */,
    0x01ffff00 /* 14=COLOUR_YELLOW  */, 0x01ffffff /* 15=COLOUR_WHITE    */
  }; // Return the index
  return cpaNDXtoRGB[ccIndex];
}
/* -- Console stuff, no where else to put it really ------------------------ */
struct ConLine                         // Console line data structure
{ /* -- Public variables --------------------------------------------------- */
  const double     dTime;              // Line time
  const ConColour  ccColour;           // Line colour index
  const StdString  strLine;            // Line data
  /* -- Initialiser constructor -------------------------------------------- */
  ConLine(const double dNTime, const ConColour ccNColour,
    StdString &&strNLine) :
    /* -- Initialisers ----------------------------------------------------- */
    dTime(dNTime), ccColour(ccNColour), strLine{StdMove(strNLine)}
    /* -- No code ---------------------------------------------------------- */
    {}
};/* ----------------------------------------------------------------------- */
using ConLines           = StdList<ConLine>;                 // Con lines data
using ConLinesConstIt    = ConLines::const_iterator;         // " fwd const it
using ConLinesRevIt      = ConLines::reverse_iterator;       // " reverse it
using ConLinesConstRevIt = ConLines::const_reverse_iterator; // " const
/* ------------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* ========================================================================= */
namespace IConLib {                    // Console library namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace IArgs::P;              using namespace IConDef::P;
using namespace ICVarDef::P;           using namespace IStd::P;
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* ========================================================================= **
** ######################################################################### **
** ## BASE ENGINE COMMANDS DEFINES                                        ## **
** ######################################################################### **
** ------------------------------------------------------------------------- */
enum ConCmdEnums : unsigned
{ /* ----------------------------------------------------------------------- */
  CC_ARCHIVES, CC_ARESET,   CC_ASSETS,    CC_AUDINS,  CC_AUDIO,
  CC_AUDOUTS,  CC_BINS,     CC_CERTS,     CC_CLA,     CC_CLH,
  CC_CLS,      CC_CMDS,     CC_CON,       CC_CONLOG,  CC_CPU,
  CC_CRASH,    CC_CREDITS,  CC_CRESET,    CC_CVARS,   CC_CVCLR,
  CC_CVI,      CC_CVLOAD,   CC_CVNPK,     CC_CVPEND,  CC_CVSAVE,
  CC_DIR,      CC_ENV,      CC_EVENTS,    CC_FBOS,    CC_FILES,
  CC_FIND,     CC_FONTS,    CC_FTFS,      CC_GPU,     CC_GRESET,
  CC_IMAGES,   CC_IMGFMTS,  CC_INPUT,     CC_JSONS,   CC_LCALC,
  CC_LCMDS,    CC_LEND,     CC_LEXEC,     CC_LFUNCS,  CC_LG,
  CC_LGC,      CC_LOG,      CC_LOGCLR,    CC_LPAUSE,  CC_LRESET,
  CC_LRESUME,  CC_LSTACK,   CC_LVARS,     CC_MASKS,   CC_MEM,
  CC_MLIST,    CC_MODS,     CC_OBJS,      CC_OGLEXT,  CC_OGLFUNC,
  CC_PALETTES, CC_PCMFMTS,  CC_PCMS,      CC_QUIT,    CC_RESTART,
  CC_SAMPLES,  CC_SHADERS,  CC_SHOT,      CC_SOCKETS, CC_SOCKRESET,
  CC_SOURCES,  CC_SQLCHECK, CC_SQLDEFRAG, CC_SQLEND,  CC_SQLEXEC,
  CC_SQLS,     CC_STATS,    CC_STOPALL,   CC_STREAMS, CC_SYSTEM,
  CC_TEXTURES, CC_THREADS,  CC_TIME,      CC_URLS,    CC_VERSION,
  CC_VIDEOS,   CC_VMLIST,   CC_VRESET,    CC_WRESET,
  /* ----------------------------------------------------------------------- */
  MAX_CONCMD                           // Maximum console commands
};/* ======================================================================= */
/* ######################################################################### **
** ## BASE ENGINE COMMANDS TYPEDEFS                                       ## **
** ######################################################################### **
** ------------------------------------------------------------------------- */
using ConCbFunc = void(*)(const Args &); // Cmd callback
/* -- Console library command structure ------------------------------------ */
template<class StrType>
  requires StdIsString<StrType>
struct ConLibBase
{ /* -- Public variables --------------------------------------------------- */
  const StrType        strName;        // Function name
  const unsigned       uMinimum,       // Minimum parameters
                       uMaximum;       // Maximum parameters
  const CoreFlagsConst cfcRequired;    // Required core flags
  const ConCbFunc      ccfFunc;        // Callback function
  /* -- Initialiser constructor -------------------------------------------- */
  ConLibBase(const StrType &strNName, const unsigned uNMinimum,
    const unsigned uNMaximum, const CoreFlagsConst cfcNRequired,
    const ConCbFunc ccfNFunc) :
    /* -- Initialisers ----------------------------------------------------- */
    strName{strNName},                 uMinimum(uNMinimum),
    uMaximum(uNMaximum),               cfcRequired(cfcNRequired),
    ccfFunc{ccfNFunc}
    /* -- No code ---------------------------------------------------------- */
    {}
};/* ----------------------------------------------------------------------- */
using ConLib           = ConLibBase<StdString>;
using ConLibStatic     = ConLibBase<StdStringView>;
using ConCmdStaticList = StdArray<const ConLibStatic, MAX_CONCMD>;
/* ------------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
