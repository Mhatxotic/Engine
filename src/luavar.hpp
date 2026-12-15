/* == LUAVAR.HPP =========================================================== **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## Handles Lua CVars.                                                  ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace ILuaVariable {               // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace ICollector::P;         using namespace ICommon::P;
using namespace IConsole::P;           using namespace ICVarDef::P;
using namespace ICVars::P;             using namespace IError::P;
using namespace IGCHelper::P;          using namespace ILog::P;
using namespace ILookupMap::P;         using namespace ILuaBase::P;
using namespace ILuaIdent::P;          using namespace ILuaLib::P;
using namespace ILuaUtil::P;           using namespace ILuaFunc::P;
using namespace ISerial::P;            using namespace IString::P;
using namespace IStat::P;              using namespace IStd::P;
/* ------------------------------------------------------------------------- */
using LumCvEnums = LookupMap<CVarFlagsType>;
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* -- Lua cvar list types -------------------------------------------------- */
using LuaCVarPair = StdPair<LuaFunc, CVarMapIt>;
MAPPACK_BUILD(LuaCVar, const StdString, LuaCVarPair)
/* -- Variables ollector class for collector data and custom variables ----- */
CTOR_BEGIN(Variables, Variable, CLHelperUnsafe,
  /* ----------------------------------------------------------------------- */
  LuaCVarMap       lcvmMap;            // Lua cvar list
  /* ----------------------------------------------------------------------- */
  const StdStringView ssvCommaSpace;   // Command and space string
  /* -- Cvar flag type strings --------------------------------------------- */
  const LumCvEnums lceTypes;           // Types
  const LumCvEnums lceConditions;      // Conditional flags
  const LumCvEnums lcePermissions;     // Permission flags
  const LumCvEnums lceSources;         // Load reason flags
  const LumCvEnums lceOther;,          // Misc flags
);/* -- Lua variables collector and member class --------------------------- */
CTOR_MEM_BEGIN_CSLAVE(Variables, Variable, ICHelperUnsafe)
{ /* -- Private variables -------------------------------------------------- */
  LuaCVarMapIt     lcvmiIt;            // Iterator to command Console gives us
  /* -- Returns the lua console command list ------------------------------- */
  static LuaCVarMap &GetLuaVarList() { return cVariables->lcvmMap; }
  /* -- Returns the end of the lua console command list -------------------- */
  static LuaCVarMapIt GetLuaVarListEnd() { return GetLuaVarList().end(); }
  /* == Cvar updated callback for Lua ============================== */ public:
  static CVarReturn LuaCallbackStatic(CVarItem &cviVar,
    const StdString &strVal)
  { // Find cvar and ignore if we don't have it yet! This can happen if the
    // variable is initialising for the first time. We haven't added the
    // variable to cvmActive yet and we don't want to until the CVARS system
    // has created the variable.
    const LuaCVarMapIt lcvmpIt{ GetLuaVarList().find(cviVar.CVarGetVar()) };
    if(lcvmpIt == GetLuaVarListEnd()) return ACCEPT;
    // Save stack position and restore it on exception or scope exit
    const LuaStackSaver lSS{ cLuaFuncs->LuaRefGetState() };
    // Call the Lua callback assigned. We're expecting one or two return values
    // but Lua will add nil's what wasn't specified.
    lcvmpIt->second.first.LuaFuncProtectedDispatch(2,
      strVal, cviVar.CVarGetVar());
    // Get location of success return value
    const int iBIndex = LuaBaseGetTop(cLuaFuncs->LuaRefGetState()) - 1;
    const bool bResult = LuaUtilGetBool(cLuaFuncs->LuaRefGetState(), iBIndex);
    // Get location of optional second string parameter which will force a
    // different value for the cvar and return cvar to engine if not a string.
    const int iSIndex = iBIndex + 1;
    if(!LuaBaseIsStr(cLuaFuncs->LuaRefGetState(), iSIndex))
      return BoolToCVarReturn(bResult);
    // Replace the current value with the guest author specified value.
    cviVar.CVarGetModifyableValue() =
      LuaUtilToCppString(cLuaFuncs->LuaRefGetState(), iSIndex);
    // Return result of how to handle the returned string
    return bResult ? ACCEPT_HANDLED_FORCECOMMIT : ACCEPT_HANDLED;
  }
  /* -- Get lua cvar list pair --------------------------------------------- */
  LuaCVarPair &Pair() const { return lcvmiIt->second; }
  /* -- Get engine cvar list iterator -------------------------------------- */
  const CVarMapIt &Iterator() const { return Pair().second; }
  /* -- Unregister the console command from lua -------------------- */ public:
  const StdString &Name() const { return lcvmiIt->first; }
  /* -- Get cvar data ------------------------------------------------------ */
  CVarItem &Data() const { return Iterator()->second; }
  /* -- Get current value as specified type -------------------------------- */
  const StdString &GetString() const
    { return cCVars->CVarsGetStrIt(Iterator()); }
  lua_Number GetNumber() const { return StrToNum<lua_Number>(GetString()); }
  lua_Integer GetInteger() const { return StrToNum<lua_Integer>(GetString()); }
  bool GetBoolean() const { return StrToNum<int>(GetString()) != 0; }
  /* -- Commit the variable ------------------------------------------------ */
  CVarCommitResult Commit() { return cCVars->CVarsCommitIt(Iterator()); }
  /* -- Get default value as string ---------------------------------------- */
  StdString Default() const { return cCVars->CVarsGetDefStrIt(Iterator()); }
  /* -- Reset default value ------------------------------------------------ */
  void Reset() const { cCVars->CVarsResetIt(Iterator()); }
  /* -- Returns if value is empty ------------------------------------------ */
  bool Empty() const { return GetString().empty(); }
  bool NotEmpty() const { return !Empty(); }
  /* -- Set value from different types ------------------------------------- */
  CVarSetEnums SetString(const StdStringView &ssvValue) const
    { return cCVars->CVarsSetIt(Iterator(), ssvValue, PLUA); }
  CVarSetEnums Clear() const
    { return SetString(cCommon->CommonBlankStr()); }
  CVarSetEnums SetBoolean(const bool bState) const
    { return SetString(bState ?
        cCommon->CommonOne() : cCommon->CommonZero()); }
  CVarSetEnums SetInteger(const lua_Integer liValue) const
    { return SetString(StrFromNum(liValue)); }
  CVarSetEnums SetNumber(const lua_Number lnValue) const
    { return SetString(StrFromNum(lnValue, 0, 15)); }
  /* -- Register user console command from lua ----------------------------- */
  void Init(lua_State*const lS, const StdStringView &ssvName,
    const StdStringView &ssvDefault, const CVarFlagsConst cvfcFlags)
  { // Check that the variable name is valid
    if(!cCVars->CVarsIsValidVarName(ssvName))
      XC("CVar name is not valid!",
        "Variable", ssvName, "Minimum", cCVars->stCVarMinLength,
        "Maximum",  cCVars->stCVarMaxLength);
    // Make sure cvar doesn't already exist
    if(cCVars->CVarsIsVarExist(ssvName))
      XC("CVar already registered!", "Variable", ssvName);
    // Get all the flags in the types mask
    switch(cvfcFlags.FlagAnd(TMASK))
    { // Only types specified on their own are valid
      case TSTRING: case TINTEGER: case TFLOAT: case TBOOLEAN: break;
      // Anything else?
      default: XC("CVar flags have none or mixed types!",
        "Variable", ssvName, "Flags", cvfcFlags.FlagGet());
    }
    // Since the userdata for this class object is at arg 5, we need to make
    // sure the callback function is ahead of it in arg 6 or the LuaFunc()
    // class which calls luaL_ref will fail as it ONLY reads position -1.
    LuaBasePushValue(lS, 4);
    // Save the function at the top of the stack used for the callback
    lcvmiIt = ctParent.lcvmMap.insert(GetLuaVarListEnd(), {
      StdString{ ssvName },
      make_pair(LuaFunc{ StrAppend("CV:", ssvName), true },
        cCVars->CVarsGetVarListEnd())
    }); // Register the variable and set the iterator to the new cvar.
    Pair().second = cCVars->CVarsRegister(ssvName, ssvDefault,
      LuaCallbackStatic, CVarFlagsConst{ cvfcFlags | SLUA | PANY });
    // Register the object in collector
    CollectorRegister();
  }
  /* -- Register existing internal engine variable as a Lua variable ------- */
  void InitInternal(const CVarMapIt &cvmiIt)
  { // Get reference to cvar name
    const StdString &ssvName = cvmiIt->first;
    // Insert a new variable
    lcvmiIt = ctParent.lcvmMap.insert(GetLuaVarListEnd(), { ssvName,
      make_pair(LuaFunc{ ssvName, false }, cCVars->CVarsGetVarListEnd()) });
    // Lock the variable so Lua does not garbage collect it
    LockSet();
    // Register the variable and set the iterator to the new cvar.
    Pair().second = cvmiIt;
  }
  /* -- Basic constructor with no init ------------------------------------- */
  Variable() :
    /* -- Initialisers ----------------------------------------------------- */
    ICHelperVariable{ cVariables },    // Initialise with NO registration
    SerialSlave{ ctParent.Serial() },  // Initialise identification number
    lcvmiIt{ GetLuaVarListEnd() }      // Initialise iterator to the last
    /* --------------------------------------------------------------------- */
    {}
  /* -- Destructor that unregisters the cvar ------------------------------- */
  DTORHELPER(~Variable,
    // Return if the iterator is invalid?
    if(lcvmiIt == GetLuaVarListEnd()) return;
    // Unregister the cvar if valid and registered by Lua
    const CVarMapIt &cvmiIt = Iterator();
    if(cvmiIt != cCVars->CVarsGetVarListEnd() &&
       cvmiIt->second.FlagIsSet(SLUA))
      cCVars->CVarsUnregister(cvmiIt);
    // Remove the lua var
    GetLuaVarList().erase(lcvmiIt);
  )
};/* ----------------------------------------------------------------------- */
CTOR_END(Variables, Variable, VARIABLE,,,, // Finish off collector class
/* ------------------------------------------------------------------------- */
ssvCommaSpace{ ", " },
/* ------------------------------------------------------------------------- */
lceTypes{{                             // Cvar types
  IDMAPSTR(TBOOLEAN),                  IDMAPSTR(TFLOAT),
  IDMAPSTR(TINTEGER),                  IDMAPSTR(TSTRING),
}, "NONE" },
/* ------------------------------------------------------------------------- */
lceConditions{{                        // Conditional flags
  IDMAPSTR(CALPHA),                    IDMAPSTR(CDEFLATE),
  IDMAPSTR(CEMPTY),                    IDMAPSTR(CFILENAME),
  IDMAPSTR(CNOTEMPTY),                 IDMAPSTR(CNUMERIC),
  IDMAPSTR(CPOW2),                     IDMAPSTR(CPROTECTED),
  IDMAPSTR(CSAVEABLE),                 IDMAPSTR(CTRUSTEDFN),
  IDMAPSTR(CUNSIGNED),
}, "NONE" },
/* ------------------------------------------------------------------------- */
lcePermissions{{                       // Permission flags
  IDMAPSTR(PAPPCFG),                   IDMAPSTR(PCMDLINE),
  IDMAPSTR(PCONSOLE),                  IDMAPSTR(PLUA),
  IDMAPSTR(PUDB),
}, "NONE" },
/* ------------------------------------------------------------------------- */
lceSources{{                           // Load sources
  IDMAPSTR(SAPPCFG),                   IDMAPSTR(SCMDLINE),
  IDMAPSTR(SCONSOLE),                  IDMAPSTR(SLUA),
  IDMAPSTR(SUDB),
}, "NONE" },
/* ------------------------------------------------------------------------- */
lceOther{{                             // Misc flags
  IDMAPSTR(COMMIT),                    IDMAPSTR(COMMITTED),
  IDMAPSTR(COMMITNOCHECK),             IDMAPSTR(CONFIDENTIAL),
  IDMAPSTR(LOADED),                    IDMAPSTR(LOCKED),
  IDMAPSTR(MCOMPACT),                  IDMAPSTR(MLOWER),
  IDMAPSTR(MTRIM),                     IDMAPSTR(MUPPER),
  IDMAPSTR(PURGE),
}, "NONE" }
);/* -- Return human readable string about CVar ---------------------------- */
static StdString VariablesMakeInformation(const CVarItem &cviVar)
{ // Comma
  // Print data about the cvar
  return StrFormat("Status for '$'...\n"
    "- Callback: $.\n"                 "- Flags: 0x$$$.\n"
    "- Type: $.\n"                     "- Conditions: $.\n"
    "- Permissions: $.\n"              "- Source: $.\n"
    "- Other: $.\n"                    "- Default: [$/$] \"$\".\n"
    "- Modified: $.\n"                 "- Current: [$/$] \"$\".",
    cviVar.CVarGetVar(),
    StrFromBoolTF(cviVar.CVarIsTriggerSet()),
    StdIOSHex, cviVar, StdIOSDec,
    StrImplode(cVariables->lceTypes.LukMapTest(cviVar),
      cVariables->ssvCommaSpace),
    StrImplode(cVariables->lceConditions.LukMapTest(cviVar),
      cVariables->ssvCommaSpace),
    StrImplode(cVariables->lcePermissions.LukMapTest(cviVar),
      cVariables->ssvCommaSpace),
    StrImplode(cVariables->lceSources.LukMapTest(cviVar),
      cVariables->ssvCommaSpace),
    StrImplode(cVariables->lceOther.LukMapTest(cviVar),
      cVariables->ssvCommaSpace),
    cviVar.CVarGetDefLength(), cviVar.CVarGetDefCapacity(),
      cviVar.CVarGetDefValue(),
    StrFromBoolTF(cviVar.CVarIsValueChanged()),
    cviVar.CVarGetValueLength(), cviVar.CVarGetValueCapacity(),
      cviVar.CVarGetValue());
}
/* -- Return human readable tokenised string about CVar -------------==----- */
static void VariablesMakeInformationTokens(Statistic &sTable,
  const CVarItem &cviVar)
{ // Compare flags and return a character for each flag starting with...
  sTable.Data(StrFromEvalTokens({{ true,
    // Types (only one of these needs to be shown)
     cviVar.FlagIsSet(TBOOLEAN)   ? 'B' : (cviVar.FlagIsSet(TINTEGER)   ? 'I' :
    (cviVar.FlagIsSet(TFLOAT)     ? 'N' : (cviVar.FlagIsSet(CFILENAME)  ? 'F' :
    (cviVar.FlagIsSet(CTRUSTEDFN) ? 'T' : (cviVar.FlagIsSet(TSTRING)    ? 'S' :
                                    '?'))))) },
    // Operational
    { cviVar.FlagIsSet(LOADED),   'E' }, { cviVar.CVarIsTriggerSet(),  'b' },
    // Permissions
    { cviVar.FlagIsSet(PAPPCFG),  'A' }, { cviVar.FlagIsSet(PCMDLINE), 'C' },
    { cviVar.FlagIsSet(PCONSOLE), 'O' }, { cviVar.FlagIsSet(PLUA),     'L' },
    { cviVar.FlagIsSet(PUDB),     'U' },
    // Sources
    { cviVar.FlagIsSet(SAPPCFG),  'a' }, { cviVar.FlagIsSet(SCMDLINE), 'c' },
    { cviVar.FlagIsSet(SCONSOLE), 'o' }, { cviVar.FlagIsSet(SLUA),     'l' },
    { cviVar.FlagIsSet(SUDB),     'u' },
    // Conditions
    { cviVar.FlagIsSet(CDEFLATE),      'D' },
    { cviVar.FlagIsSet(CUNSIGNED),     'G' },
    { cviVar.FlagIsSet(COMMITNOCHECK), 'H' },
    { cviVar.FlagIsSet(COMMIT),        'M' },
    { cviVar.FlagIsSet(COMMITTED),     'm' },
    { cviVar.FlagIsSet(CONFIDENTIAL),  'N' },
    { cviVar.FlagIsSet(CPROTECTED),    'P' },
    { cviVar.FlagIsSet(CSAVEABLE),     's' },
    { cviVar.FlagIsSet(CPOW2),         '2' },
    { cviVar.FlagIsSet(CNOTEMPTY),     'Y' },
    { cviVar.FlagIsSet(CEMPTY),        'y' },
    // Manipulations
    { cviVar.FlagIsSet(MCOMPACT), 't' }, { cviVar.FlagIsSet(MLOWER),   'z' },
    { cviVar.FlagIsSet(MTRIM),    'R' }, { cviVar.FlagIsSet(MUPPER),   'Z' }
  // Name and value
  })).Data(cviVar.CVarGetVar()).Data(cviVar.CVarGetValueSafe());
}
/* -- Enumerate a list ----------------------------------------------------- */
template<class MapType>
  static StdString VariablesMakeList(const MapType &mtMap,
    const StdString &strFilter)
{ // Get pending cvars list and ignore if empty
  if(mtMap.empty()) return "No cvars exist in this category!";
  // Try to find the cvar outright first (only make work when not in release)
  using MapTypeConstIt = MapType::const_iterator;
  const MapTypeConstIt mtciExactIt{ mtMap.find(strFilter) };
  if(mtciExactIt != mtMap.cend())
  { // Type could either be CVarMap?
    if constexpr(StdIsSame<MapType, CVarMap>)
      return VariablesMakeInformation(mtciExactIt->second);
    // ..or the type could either be LuaCVarMap
    else if constexpr(StdIsSame<MapType, LuaCVarMap>)
      return VariablesMakeInformation(mtciExactIt->second.second->second);
  } // Try as a lower bound (partial) check?
  MapTypeConstIt mtciIt{ mtMap.lower_bound(strFilter) };
  if(mtciIt != mtMap.cend())
  { // Formatted output. Can assume all variables will be printed
    Statistic sTable;
    sTable.Header("FLAGS").Header("NAME", false).Header("VALUE", false)
          .Reserve(mtMap.size());
    // Number of variables matched and tokens mask
    size_t stMatched = 0;
    // Build output string
    do
    { // If no match found? return original string
      const StdString &strKey = mtciIt->first;
      if(strKey.compare(0, strFilter.size(), strFilter)) continue;
      // Increment matched counter
      ++stMatched;
      // Type could either be CVarMap?
      if constexpr(StdIsSame<MapType, CVarMap>)
        VariablesMakeInformationTokens(sTable, mtciIt->second);
      // ..or the type could either be LuaCVarMap
      else if constexpr(StdIsSame<MapType, LuaCVarMap>)
        VariablesMakeInformationTokens(sTable, mtciIt->second.second->second);
    } // Until no more commands
    while(++mtciIt != mtMap.cend());
    // Print output if we matched commands
    if(stMatched) return StrFormat("$$ of $ matched.", sTable.Finish(),
        stMatched, StrPluraliseNum(mtMap.size(), "cvar", "cvars"));
  } // No matches
  return StrFormat("No match from $.",
    StrPluraliseNum(mtMap.size(), "cvar", "cvars"));
}
/* ------------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
