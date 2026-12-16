/* == CVARDEF.HPP ========================================================== **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This module defines cvar names, default values and flags. Theres no ## **
** ## actual code, just definitions!                                      ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace ICVarDef {                   // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace IFlags::P;
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* -- Public typedefs ------------------------------------------------------ */
enum CVarReturn : unsigned             // Callback return values
{ /* ----------------------------------------------------------------------- */
  DENY,                                // [0] New cvar value is not acceptable
  ACCEPT,                              // [1] New var value is acceptable
  ACCEPT_HANDLED,                      // [2] CBfunc changes cvarData.strValue
  ACCEPT_HANDLED_FORCECOMMIT,          // [3] Same as above but mark to commit
};/* == Convert bool result cvar accept or deny ============================ */
static CVarReturn BoolToCVarReturn(const bool bState)
  { return bState ? ACCEPT : DENY; }
static bool CVarToBoolReturn(const CVarReturn cvState)
  { return cvState != DENY; }
/* -- Helper function to just set a value and return accept ---------------- */
template<typename AnyToType, typename AnyFromType>
  static CVarReturn CVarSimpleSetInt(AnyToType &atTo,
    const AnyFromType atFrom)
      { atTo = atFrom; return ACCEPT; }
template<typename AnyToType, typename AnyFromType, typename AnyRangeType>
  static CVarReturn CVarSimpleSetIntNL(AnyToType &atTo,
    const AnyFromType atFrom, const AnyRangeType artNL)
      { return atFrom < artNL ? DENY : CVarSimpleSetInt(atTo, atFrom); }
template<typename AnyToType, typename AnyFromType, typename AnyRangeType>
  static CVarReturn CVarSimpleSetIntNG(AnyToType &atTo,
    const AnyFromType atFrom, const AnyRangeType artNG)
      { return atFrom > artNG ? DENY : CVarSimpleSetInt(atTo, atFrom); }
template<typename AnyToType, typename AnyFromType, typename AnyRangeType>
  static CVarReturn CVarSimpleSetIntNGE(AnyToType &atTo,
    const AnyFromType atFrom, const AnyRangeType artNGE)
      { return atFrom >= artNGE ? DENY : CVarSimpleSetInt(atTo, atFrom); }
template<typename AnyToType, typename AnyFromType, typename AnyRangeType>
  static CVarReturn CVarSimpleSetIntNLG(AnyToType &atTo,
    const AnyFromType atFrom, const AnyRangeType artNL,
    const AnyRangeType artNG)
      { return atFrom < artNL || atFrom > artNG ?
          DENY : CVarSimpleSetInt(atTo, atFrom); }
template<typename AnyToType, typename AnyFromType, typename AnyRangeType>
  static CVarReturn CVarSimpleSetIntNLGE(AnyToType &atTo,
    const AnyFromType atFrom, const AnyRangeType artNL,
    const AnyRangeType artNGE)
      { return atFrom < artNL || atFrom >= artNGE ?
          DENY : CVarSimpleSetInt(atTo, atFrom); }
/* ------------------------------------------------------------------------- */
BUILD_FLAGS(unsigned, Core,            // Engine mode flags
  /* ----------------------------------------------------------------------- */
  CFL_BASIC             {CoreFlag[0]}, // No flags?
  CFL_TEXT              {CoreFlag[1]}, // Want text mode console?
  CFL_AUDIO             {CoreFlag[2]}, // Want audio sub-system?
  CFL_VIDEO             {CoreFlag[3]}, // Want opengl window?
  CFL_TIMER             {CoreFlag[4]}, // Want frame limiter?
  /* ----------------------------------------------------------------------- */
  CFL_AUDIOVIDEO{ CFL_AUDIO | CFL_VIDEO },
  CFL_MASK{ CFL_TEXT | CFL_AUDIOVIDEO | CFL_TIMER }
);/* ----------------------------------------------------------------------- */
BUILD_FLAGS(uint64_t, CVar,            // CVar flags
  /* -- Other -------------------------------------------------------------- */
  NONE                  {CVarFlag[0]}, // No flags?
  /* -- Types (T) ---------------------------------------------------------- */
  TBOOLEAN              {CVarFlag[1]}, // Variable is a boolean?
  TFLOAT                {CVarFlag[2]}, // Variable is a float?
  TINTEGER              {CVarFlag[3]}, // Variable is a integer?
  TSTRING               {CVarFlag[4]}, // Variable is a string?
  /* -- Conditional (C) ---------------------------------------------------- */
  CALPHA               {CVarFlag[10]}, // Var string can contain letters?
  CDEFLATE             {CVarFlag[11]}, // Variable is compressed?
  CEMPTY               {CVarFlag[12]}, // Variable can only be empty (internal)
  CFILENAME            {CVarFlag[13]}, // Variable must be a valid filename?
  CNOTEMPTY            {CVarFlag[14]}, // Var can't be empty (str) or 0? (int)
  CNUMERIC             {CVarFlag[15]}, // Variable string can contain numerics?
  CPOW2                {CVarFlag[16]}, // Variable integer must be power of 2?
  CPROTECTED           {CVarFlag[17]}, // Variable is protected?
  CSAVEABLE            {CVarFlag[18]}, // Variable is written to database?
  CUNSIGNED            {CVarFlag[19]}, // Variable must be unsigned?
  /* -- Manipulation (M) --------------------------------------------------- */
  MCOMPACT             {CVarFlag[20]}, // Variable string recovers memory?
  MLOWER               {CVarFlag[21]}, // Variable string should be lowcased?
  MTRIM                {CVarFlag[22]}, // Variable string should be trimmed?
  MUPPER               {CVarFlag[23]}, // Variable string should be upcased?
  /* -- Privates (Used internally) ----------------------------------------- */
  COMMIT               {CVarFlag[30]}, // Variable should be committed to DB?
  COMMITTED            {CVarFlag[31]}, // Variable has been committed to DB?
  COMMITNOCHECK        {CVarFlag[32]}, // Commit even if default/value match?
  CONFIDENTIAL         {CVarFlag[33]}, // Variable not readable by lua?
  CTRUSTEDFN           {CVarFlag[34]}, // Variable is a trusted filename?
  LOADED               {CVarFlag[35]}, // Variable value was loaded from db?
  LOCKED               {CVarFlag[36]}, // Cannot unreg this in callback?
  PURGE                {CVarFlag[37]}, // Var should be purged from DB?
  /* -- Sources (S) [Private] (order is priority!) ------------------------- */
  SCMDLINE             {CVarFlag[40]}, // Set from command-line?
  SAPPCFG              {CVarFlag[41]}, // Set from application manifest?
  SUDB                 {CVarFlag[42]}, // Set from database?
  SCONSOLE             {CVarFlag[43]}, // Set from console?
  SLUA                 {CVarFlag[44]}, // Set from lua?
  /* -- Permissions (P) [Private] ------------------------------------------ */
  PAPPCFG              {CVarFlag[50]}, // Variable can be changed by system?
  PCMDLINE             {CVarFlag[51]}, // Variable can be changed at boot?
  PCONSOLE             {CVarFlag[52]}, // Variable can be changed by console?
  PLUA                 {CVarFlag[53]}, // Variable can be changed by lua?
  PUDB                 {CVarFlag[54]}, // Variable can be changed by udb?
  /* -- Collections -------------------------------------------------------- */
  TUINTEGER{ TINTEGER | CUNSIGNED },   // Shortcut to unsigned type
  TUFLOAT{ TFLOAT | CUNSIGNED },       // Shortcut to 'unsigned float' type
  TINTEGERSAVE{ TINTEGER | CSAVEABLE }, // Shortcut to int + saveable
  TFLOATSAVE{ TFLOAT | CSAVEABLE },    // Shortcut to float + saveable
  TUINTEGERSAVE{ TUINTEGER | CSAVEABLE }, // Shortcut to uint + saveable
  TUFLOATSAVE{ TUFLOAT | CSAVEABLE },  // Shortcut to unsigned float + saveable
  TSTRINGSAVE{ TSTRING | CSAVEABLE },  // Shortcut to string + saveable
  TBOOLEANSAVE{ TBOOLEAN | CSAVEABLE }, // Shortcut to boolean + saveable
  CALPHANUMERIC{ CALPHA | CNUMERIC },  // Only alphanumeric characeters
  SANY{ SCMDLINE | SAPPCFG | SUDB | SCONSOLE | SLUA }, // Any source
  CVREGMASK{ COMMIT | SANY },          // Registration mask bits
  PNOUI{ PCMDLINE | PAPPCFG },         // Variable can't be changed running?
  PANY{ PNOUI | PUDB | PCONSOLE | PLUA }, // All perms granted to modify
  /* -- Allowed manipulation bits ------------------------------------------ */
  MMASK{ MCOMPACT | MLOWER | MTRIM | MUPPER },
  /* -- Allowed type bits -------------------------------------------------- */
  TMASK{ TBOOLEAN | TFLOAT | TINTEGER | TSTRING },
  /* -- All the allowed specified bits ------------------------------------- */
  CVMASK{ CALPHA | CDEFLATE | CFILENAME | CNOTEMPTY | CNUMERIC | CPOW2 |
    CPROTECTED | CSAVEABLE | CUNSIGNED | MMASK | TMASK }
);/* ----------------------------------------------------------------------- */
class CVarItem;                        // (Prototype) Cvar callback data
using CbFunc = CVarReturn (*)(CVarItem&, const StdString&); // Cb return type
/* ------------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* ========================================================================= **
** ######################################################################### **
** ## BASE ENGINE CVARS LIST                                              ## **
** ######################################################################### **
** ## Please note that if you add more and/or modify this order then you  ## **
** ## need to update the 'cvKeyValueStaticList' list below this scope and ## **
** ## then the 'cvEngList' list in 'cvarlib.hpp'.                         ## **
** ######################################################################### **
** ------------------------------------------------------------------------- */
namespace ICVarLib {                   // Start of private module namespace
/* ------------------------------------------------------------------------- */
using namespace ICVarDef::P;
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* ------------------------------------------------------------------------- */
enum CVarEnums : size_t                // CVars list (cvarlib.hpp for bodies)
{ /* -- Critical cvars (order is critical!) -------------------------------- */
  APP_CMDLINE,      LOG_LEVEL,         AST_LZMABUFFER,      AST_PIPEBUFFER,
  AST_FSOVERRIDE,   AST_EXEBUNDLE,     AST_BASEDIR,         AST_BUNDLES,
  APP_ACTIVESET,    APP_CONFIG,        APP_AUTHOR,          APP_SHORTNAME,
  AST_HOMEDIR,      AST_MODBUNDLE,     AST_SAFETYMODE,      SQL_RETRYSUSPEND,
  SQL_ERASEEMPTY,   SQL_RETRYCOUNT,    SQL_LASCOUNT,        SQL_LASSIZE,
  SQL_DB,           SQL_LOCKINGMODE,   SQL_MAXSIZE,         SQL_TEMPSTORE,
  SQL_SYNCHRONOUS,  SQL_JOURNALMODE,   SQL_AUTOVACUUM,      SQL_FOREIGNKEYS,
  SQL_INCVACUUM,    SQL_DEFAULTS,      SQL_LOADCONFIG,      SQL_SOFTLIMIT,
  SQL_HARDLIMIT,    APP_CFLAGS,        LOG_LINES,           LOG_APPEND,
  LOG_FILE,         APP_LONGNAME,      ERR_INSTANCE,
  /* -- Object cvars ------------------------------------------------------- */
  OBJ_ARCHIVEMAX,   OBJ_ASSETMAX,      OBJ_ATLASMAX,        OBJ_BINMAX,
  OBJ_CLIPMAX,      OBJ_CMDMAX,        OBJ_CVARIMAX,        OBJ_CVARMAX,
  OBJ_FBOMAX,       OBJ_FILEMAX,       OBJ_FONTMAX,         OBJ_FTFMAX,
  OBJ_FUNCMAX,      OBJ_IMGMAX,        OBJ_JSONMAX,         OBJ_MASKMAX,
  OBJ_PCMMAX,       OBJ_SAMPLEMAX,     OBJ_SHADERMAX,       OBJ_SOCKETMAX,
  OBJ_SOURCEMAX,    OBJ_SQLMAX,        OBJ_SSHOTMAX,        OBJ_STATMAX,
  OBJ_STREAMMAX,    OBJ_TEXTUREMAX,    OBJ_THREADMAX,       OBJ_URLMAX,
  OBJ_VIDEOMAX,
  /* -- Base cvars --------------------------------------------------------- */
  APP_DESCRIPTION,  APP_VERSION,       APP_ICON,            APP_COPYRIGHT,
  APP_WEBSITE,      APP_TICKRATE,      APP_DELAY,           APP_TITLE,
  /* -- Error cvars -------------------------------------------------------- */
  ERR_ADMIN,        ERR_CHECKSUM,      ERR_DEBUGGER,        ERR_MINVRAM,
  ERR_MINRAM,
  /* -- Lua cvars ---------------------------------------------------------- */
  LUA_CACHE,        LUA_DEBUGLOCALS,   LUA_ERRIGNORE,       LUA_ERRMODE,
  LUA_GCMAJMIN,     LUA_GCMINMUL,      LUA_GCMINMAJ,        LUA_GCMODE,
  LUA_GCPAUSE,      LUA_GCSTEPMUL,     LUA_GCSTEPSIZE,      LUA_LASTVER,
  LUA_RANDOMSEED,   LUA_SCRIPT,        LUA_SIZESTACK,       LUA_TICKCHECK,
  LUA_TICKTIMEOUT,
  /* -- Audio cvars -------------------------------------------------------- */
  AUD_CHECK,        AUD_DELAY,         AUD_FMVVOL,          AUD_HRTF,
  AUD_INTERFACE,    AUD_NUMSOURCES,    AUD_SAMVOL,          AUD_STRBUFCOUNT,
  AUD_STRBUFFER,    AUD_STRVOL,        AUD_VERSION,         AUD_VOL,
  /* -- Console cvars ------------------------------------------------------ */
  CON_KEYPRIMARY,   CON_KEYSECONDARY,  CON_AUTOCOMPLETE,    CON_AUTOSCROLL,
  CON_AUTOCOPYCVAR, CON_HEIGHT,        CON_BLOUTPUT,        CON_BLINPUT,
  CON_DISABLED,     CON_CVSHOWFLAGS,   CON_BGCOLOUR,        CON_BGTEXTURE,
  CON_ENABLEBREAK,  CON_FONT,          CON_FONTFLAGS,       CON_FONTCOLOUR,
  CON_FONTHEIGHT,   CON_FONTPADDING,   CON_FONTPCMIN,       CON_FONTPCMAX,
  CON_FONTSCALE,    CON_FONTSPACING,   CON_FONTLSPACING,    CON_FONTWIDTH,
  CON_FONTTEXSIZE,  CON_GCWTERM,       CON_INPREFRESH,      CON_INPUTMAX,
  CON_OUTPUTMAX,    CON_PAGELINES,     CON_TMCCOLS,         CON_TMCROWS,
  CON_TMCREFRESH,   CON_TMCNOCLOSE,    CON_TMCTFORMAT,
  /* -- Fmv cvars ---------------------------------------------------------- */
  FMV_ABUFFER,      FMV_IOBUFFER,      FMV_DEADBAND,
  /* -- Input cvars -------------------------------------------------------- */
  INP_CLAMPMOUSE,   INP_JOYDEFFDZ,     INP_JOYDEFRDZ,       INP_FSTOGGLER,
  INP_LOCKKEYMODS,  INP_RAWMOUSE,      INP_STICKYKEY,       INP_STICKYMOUSE,
  /* -- Network cvars ------------------------------------------------------ */
  NET_CBPFLAG1,     NET_CBPFLAG2,      NET_BUFFER,          NET_RTIMEOUT,
  NET_STIMEOUT,     NET_CIPHERTLSv1,   NET_CIPHERTLSv13,    NET_CASTORE,
  NET_OCSP,         NET_USERAGENT,
  /* -- Video cvars -------------------------------------------------------- */
  VID_API,          VID_CTXMAJOR,      VID_CTXMINOR,        VID_CLEAR,
  VID_CLEARCOLOUR,  VID_DBLBUFF,       VID_DEBUG,           VID_FBALPHA,
  VID_FBBLUE,       VID_FBGREEN,       VID_FBRED,           VID_FS,
  VID_FSAA,         VID_FORWARD,       VID_FSMODE,          VID_GAMMA,
  VID_GASWITCH,     VID_HIDPI,         VID_MONITOR,         VID_NOERRORS,
  VID_ORASPMAX,     VID_ORASPMIN,      VID_ORHEIGHT,        VID_ORWIDTH,
  VID_PROFILE,      VID_QCOMPRESS,     VID_QLINE,           VID_QPOLYGON,
  VID_QSHADER,      VID_RCMDS,         VID_RDFBO,           VID_RDTEX,
  VID_RELEASE,      VID_RFBO,          VID_RFLOATS,         VID_ROBUSTNESS,
  VID_SIMPLEMATRIX, VID_SRGB,          VID_SSTYPE,          VID_STEREO,
  VID_SUBPIXROUND,  VID_TEXFILTER,     VID_VSYNC,
  /* -- Window cvars ------------------------------------------------------- */
  WIN_ALPHA,        WIN_ASPECT,        WIN_BORDER,          WIN_CLOSEABLE,
  WIN_FLOATING,     WIN_FOCUSED,       WIN_HEIGHT,          WIN_HEIGHTMAX,
  WIN_HEIGHTMIN,    WIN_MAXIMISED,     WIN_MINIMISEAUTO,    WIN_POSX,
  WIN_POSY,         WIN_SIZABLE,       WIN_WIDTH,           WIN_WIDTHMAX,
  WIN_WIDTHMIN,
  /* -- Logging cvars ------------------------------------------------------ */
  LOG_CREDITS,      LOG_DYLIBS,
  /* -- Other cvars -------------------------------------------------------- */
  COM_FLAGS,
  /* -- Misc (do not (re)move) --------------------------------------------- */
  CVAR_MAX,                            // Maximum cvars
  CVAR_FIRST = APP_CMDLINE,            // The first cvar item
};/* ----------------------------------------------------------------------- */
struct CVarItemStatic                  // Start of CVar static struct
{ /* ----------------------------------------------------------------------- */
  const CoreFlagsConst cfcRequired;    // Required core flags
  const StdStringView  ssvVar,         // Variable name from C-String
                       ssvValue;       // Variable default value from C-String
  const CbFunc         cbTrigger;      // Callback trigger event
  const CVarFlagsConst cFlags;         // Variable flags
};/* ----------------------------------------------------------------------- */
using CVarItemStaticList = StdArray<const CVarItemStatic, CVAR_MAX>;
/* ------------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
