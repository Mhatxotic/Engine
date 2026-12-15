/* == LLVAR.HPP ============================================================ **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## Defines the 'Variable' namespace and methods for the guest to use   ## **
** ## in registering their own cvars. This file is invoked by             ## **
** ## 'lualib.hpp'.                                                       ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ========================================================================= **
** ######################################################################### **
** ========================================================================= */
// % Variable
/* ------------------------------------------------------------------------- */
// ! The Variable class allows creation and manipulation of console commands
/* ========================================================================= */
namespace LLVariable {                 // Console namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace ICVars::P;             using namespace ICVarLib::P;
using namespace ILua::P;               using namespace ILuaVariable::P;
using namespace Common;
/* ========================================================================= **
** ######################################################################### **
** ## Variable common helper classes                                      ## **
** ######################################################################### **
** -- Read Variable class argument ----------------------------------------- */
struct AgVariable : public ArClass<Variable> {
  explicit AgVariable(lua_State*const lS, const int iArg) :
    ArClass{LuaUtilGetClassRef<Variable>(lS, iArg, cVariables)}{} };
/* -- Create Variable class argument --------------------------------------- */
struct AcVariable : public ArClass<Variable> {
  explicit AcVariable(lua_State*const lS) :
    ArClass{LuaUtilClassCreateRef<Variable>(lS, cVariables)}{} };
/* -- Get Variable flags --------------------------------------------------- */
struct AgCVarId : public AgIntegerLGE<CVarEnums>
  { explicit AgCVarId(lua_State*const lS, const int iArg) :
      AgIntegerLGE{ lS, iArg, CVAR_FIRST, CVAR_MAX } {} };
/* -- Read Font flags argument --------------------------------------------- */
struct AgVariableFlags : public AgFlags<CVarFlagsConst> {
  explicit AgVariableFlags(lua_State*const lS, const int iArg) :
    AgFlags{ lS, iArg, CVMASK }{} };
/* ========================================================================= **
** ######################################################################### **
** ## Variable:* methods                                                  ## **
** ######################################################################### **
** ========================================================================= */
// $ Variable:Destroy
// ? Unregisters the specified console command.
/* ------------------------------------------------------------------------- */
LLFUNC(Destroy, 0, LuaUtilClassDestroy<Variable>(lS, cVariables))
/* ========================================================================= */
// $ Variable:GetBoolean
// < Value:boolean=The engine cvar value as a boolean.
// ? Retrieves the value of the specified cvar name. An exception is raised if
// ? the specified cvar does not exist.
/* ------------------------------------------------------------------------- */
LLFUNC(GetBoolean, 1, LuaUtilPushVar(lS, AgVariable{lS, 1}().GetBoolean()))
/* ========================================================================= */
// $ Variable:GetInteger
// < Value:integer=The engine cvar value as an integer.
// ? Retrieves the value of the specified cvar name. An exception is raised if
// ? the specified cvar does not exist.
/* ------------------------------------------------------------------------- */
LLFUNC(GetInteger, 1, LuaUtilPushVar(lS, AgVariable{lS, 1}().GetInteger()))
/* ========================================================================= */
// $ Variable:GetNumber
// < Value:number=The engine cvar value as a number.
// ? Retrieves the value of the specified cvar name. An exception is raised if
// ? the specified cvar does not exist.
/* ------------------------------------------------------------------------- */
LLFUNC(GetNumber, 1, LuaUtilPushVar(lS, AgVariable{lS, 1}().GetNumber()))
/* ========================================================================= */
// $ Variable:GetString
// < Value:string=The engine cvar value.
// ? Retrieves the value of the specified cvar name. An exception is raised if
// ? the specified cvar does not exist.
/* ------------------------------------------------------------------------- */
LLFUNC(GetString, 1, LuaUtilPushVar(lS, AgVariable{lS, 1}().GetString()))
/* ========================================================================= */
// $ Variable:GetDefault
// < Value:string=The engine default cvar value.
// ? Retrieves the value of the specified cvar name. An exception is raised if
// ? the specified cvar does not exist.
/* ------------------------------------------------------------------------- */
LLFUNC(GetDefault, 1, LuaUtilPushVar(lS, AgVariable{lS, 1}().Default()))
/* ========================================================================= */
// $ Variable:GetId
// < Id:integer=The id of the Variable object.
// ? Returns the unique id of the Variable object.
/* ------------------------------------------------------------------------- */
LLFUNC(GetId, 1, LuaUtilPushVar(lS, AgVariable{lS, 1}().Serial()))
/* ========================================================================= */
// $ Variable:GetName
// < Name:string=The name of the console command.
// ? Returns the name of the console command this object was registered with.
/* ------------------------------------------------------------------------- */
LLFUNC(GetName, 1, LuaUtilPushVar(lS, AgVariable{lS, 1}().Name()))
/* ========================================================================= */
// $ Variable:IsDestroyed
// < Destroyed:boolean=If the Variable class is destroyed
// ? Returns if the Variable class is destroyed.
/* ------------------------------------------------------------------------- */
LLFUNC(IsDestroyed, 1,
  LuaUtilPushVar(lS, LuaUtilIsClassDestroyed(lS, cVariables)))
/* ========================================================================= */
// $ Variable:IsEmpty
// < Empty:boolean=Is the value empty?
// ? Returns if the value is empty.
/* ------------------------------------------------------------------------- */
LLFUNC(IsEmpty, 1, LuaUtilPushVar(lS, AgVariable{lS, 1}().Empty()))
/* ========================================================================= */
// $ Variable:IsNotEmpty
// < NotEmpty:boolean=Is the value not empty?
// ? Returns if the value is not empty.
/* ------------------------------------------------------------------------- */
LLFUNC(IsNotEmpty, 1, LuaUtilPushVar(lS, AgVariable{lS, 1}().NotEmpty()))
/* ========================================================================= */
// $ Variable:Save
// < Rsult:integer=The result of the save.
// ? Commits the specified variable to database. The result is one of the
// ? values inside the 'Variable.SaveResult' table.
/* ------------------------------------------------------------------------- */
LLFUNC(Save, 1, LuaUtilPushVar(lS, AgVariable{lS, 1}().Commit()))
/* ========================================================================= */
// $ Variable:SetBoolean
// > State:boolean=The new cvar value.
// < Success:integer=The return code.
// ? Sets the new value based on the specified boolean. "0" if false or "1" if
// ? true. See 'Variable.SetResult' to see the possible results.
/* ------------------------------------------------------------------------- */
LLFUNC(SetBoolean, 1,
  LuaUtilPushVar(lS, AgVariable{lS, 1}().SetBoolean(AgBoolean{lS, 2})))
/* ========================================================================= */
// $ Variable:SetDefault
// ? Resets the cvar to the default value as registered.
/* ------------------------------------------------------------------------- */
LLFUNC(SetDefault, 0, AgVariable{lS, 1}().Reset())
/* ========================================================================= */
// $ Variable:SetEmpty
// < Success:integer=The return code.
// ? Clears the variable (with an empty string). See 'Variable.SetResult' to
// ? see the possible results.
/* ------------------------------------------------------------------------- */
LLFUNC(SetEmpty, 1, LuaUtilPushVar(lS, AgVariable{lS, 1}().Clear()))
/* ========================================================================= */
// $ Variable:SetInteger
// > Value:integer=The new cvar value.
// < Success:integer=The return code.
// ? Sets the new value based on the specified integer. See
// ? 'Variable.SetResult' to see the possible results.
/* ------------------------------------------------------------------------- */
LLFUNC(SetInteger, 1,
  LuaUtilPushVar(lS, AgVariable{lS, 1}().SetInteger(AgLuaInteger{lS, 2})))
/* ========================================================================= */
// $ Variable:SetNumber
// > Value:numberr=The new cvar value.
// < Success:integer=The return code.
// ? Sets the new value based on the specified number. See
// ? 'Variable.SetResult' to see the possible results.
/* ------------------------------------------------------------------------- */
LLFUNC(SetNumber, 1,
  LuaUtilPushVar(lS, AgVariable{lS, 1}().SetNumber(AgLuaNumber{lS, 2})))
/* ========================================================================= */
// $ Variable:SetString
// > String:string=The new cvar value.
// < Success:integer=The return code.
// ? Sets the new value of the specified cvar name. An exception is raised if
// ? any error occurs. See 'Variable.SetResult' to see the possible results.
/* ------------------------------------------------------------------------- */
LLFUNC(SetString, 1,
  LuaUtilPushVar(lS, AgVariable{lS, 1}().SetString(AgString{lS, 2})))
/* ========================================================================= **
** ######################################################################### **
** ## Variable:* methods structure                                        ## **
** ######################################################################### **
** ========================================================================= */
LLRSMFBEGIN                            // Variable:* methods begin
  LLRSFUNC(Destroy),    LLRSFUNC(IsDestroyed), LLRSFUNC(IsEmpty),
  LLRSFUNC(IsNotEmpty), LLRSFUNC(GetBoolean),  LLRSFUNC(GetInteger),
  LLRSFUNC(GetNumber),  LLRSFUNC(GetString),   LLRSFUNC(GetDefault),
  LLRSFUNC(GetId),      LLRSFUNC(GetName),     LLRSFUNC(Save),
  LLRSFUNC(SetBoolean), LLRSFUNC(SetDefault),  LLRSFUNC(SetEmpty),
  LLRSFUNC(SetInteger), LLRSFUNC(SetNumber),   LLRSFUNC(SetString),
LLRSEND                                // Variable:* methods end
/* ========================================================================= **
** ######################################################################### **
** ## Variable.* non-member functions                                     ## **
** ######################################################################### **
** ========================================================================= */
// $ Variable.GetClasses
// < Count:integer=Total number of variables created.
// ? Returns the total number of variable classes currently active.
/* ------------------------------------------------------------------------- */
LLFUNC(GetClasses, 1, LuaUtilPushVar(lS, cVariables->CollectorCount()))
/* ========================================================================= */
// $ Variable.IsExist
// > String:string=The console command name to lookup.
// < Registered:boolean=True if the command is registered.
// ? Returns if the specified console command is registered which includes
// ? the built-in engine console commands too.
/* ------------------------------------------------------------------------- */
LLFUNC(IsExist, 1,
  LuaUtilPushVar(lS, cCVars->CVarsIsVarExist(AgNeString{lS, 1}())))
/* ========================================================================= */
// $ Variable.IsValid
// > Var:string=Cvar name to test.
// < Valid:boolean=Cvar name is valid.
// ? Returns true if the given string has valid characters, false if not. CVars
// ? must begin with a letter but subsequent characters can be underscores and
// ? numbers. The name must also be between 5 and 255 characters in length.
/* ------------------------------------------------------------------------- */
LLFUNC(IsValid, 1,
  LuaUtilPushVar(lS, cCVars->CVarsIsValidVarName(AgString{lS, 1}())))
/* ========================================================================= */
// $ Variable.Register
// > Name:string=The engine cvar name.
// > Default:string=The default cvar value.
// > Flags:integer=The cvar flags.
// > Callback:function=The callback global function name.
// < Class:Variable=The Variable object created.
// ? Registers the specified cvar name with the specified default value. The
// ? default value is ignored if there is already a saved value in the Sql
// ? cvars database. If the saved value is a corrupted encrypted value then
// ? the default is used. If the cvar already exists then an exception is
// ? thrown so make sure you check for it first if do not expect this call
// ? to garauntee success. Normally it is unless there is a memory allocation
// ? issue. The amount of cvars you can register is limited by the integral
// ? value of the 'obj_cvarmax' cvar. The syntax of the callback function is
// ? function(V:string){return RR:boolean,RV:string} where 'V' is the value
// ? string that was requested to be set. If 'RV' is not set then 'RR' is
// ? whether to accept (true) or deny (false) the requested change to 'V',
// ? otherwise, if 'RV' is set to a string then the actual cvar value is
// ? replaced by the 'RV' string and 'RR' refers to if the variable should be
// ? force committed to disk (true) or not (false). Note that variable values
// ? that are equal to the default value are not committed to the
// ? database. See the 'Variable.Flags' table for a list of possible flags.
/* ------------------------------------------------------------------------- */
LLFUNC(Register, 1,
  const AgNeString aName{lS, 1};
  const AgString aDefault{lS, 2};
  const AgVariableFlags aFlags{lS, 3};
  LuaUtilCheckFunc(lS, 4);
  cLua->LuaStateAssert(lS);
  AcVariable{lS}().Init(lS, aName, aDefault, aFlags))
/* ========================================================================= */
// $ Variable.SaveAll
// < Written:integer=Number of variables commited .
// ? Commits all modified variables to database. Returns number of variables
// ? written and purged. A variable is purged if it is already set to the
// ? default value as there is no need to store it.
/* ------------------------------------------------------------------------- */
LLFUNC(SaveAll, 1, LuaUtilPushVar(lS, cCVars->CVarsSaveToDatabase()))
/* ========================================================================= **
** ######################################################################### **
** ## Variable.* non-member functions structure                           ## **
** ######################################################################### **
** ========================================================================= */
LLRSBEGIN                              // Variable.* non-member functions begin
  LLRSFUNC(GetClasses), LLRSFUNC(IsExist), LLRSFUNC(IsValid),
  LLRSFUNC(Register),   LLRSFUNC(SaveAll),
LLRSEND                                // Variable.* non-member functions end
/* ========================================================================= **
** ######################################################################### **
** ## Variable.* namespace constants                                      ## **
** ######################################################################### **
** ========================================================================= */
// @ Variable.Flags
// < Data:table=A table of const string/int key pairs.
// ? Returns all the cvar flags supported by the engine in the form of a
// ? string/int key pairs which can be used with the Variable.Register()
// ? command.
/* ------------------------------------------------------------------------- */
LLRSKTBEGIN(Flags)                     // Beginning of cvar register flags
  LLRSKTITEM(C,ALPHA),                 LLRSKTITEM(C,DEFLATE),
  LLRSKTITEM(C,FILENAME),              LLRSKTITEM(C,NOTEMPTY),
  LLRSKTITEM(C,NUMERIC),               LLRSKTITEM(C,POW2),
  LLRSKTITEM(C,PROTECTED),             LLRSKTITEM(C,SAVEABLE),
  LLRSKTITEM(C,UNSIGNED),              LLRSKTITEM(M,COMPACT),
  LLRSKTITEM(M,LOWER),                 LLRSKTITEM(M,TRIM),
  LLRSKTITEM(M,UPPER),                 LLRSKTITEM(T,BOOLEAN),
  LLRSKTITEM(T,BOOLEANSAVE),           LLRSKTITEM(T,FLOAT),
  LLRSKTITEM(T,FLOATSAVE),             LLRSKTITEM(T,INTEGER),
  LLRSKTITEM(T,INTEGERSAVE),           LLRSKTITEM(T,STRING),
  LLRSKTITEM(T,STRINGSAVE),            LLRSKTITEM(T,UFLOAT),
  LLRSKTITEM(T,UFLOATSAVE),            LLRSKTITEM(T,UINTEGER),
  LLRSKTITEM(T,UINTEGERSAVE),
LLRSKTEND                              // End of cvar register status flags
/* ========================================================================= */
// @ Variable.SaveResult
// < Data:table=A table of const string/int key pairs.
// ? Returns the possible values from the 'Variable:Save()' method.
/* ------------------------------------------------------------------------- */
LLRSKTBEGIN(SaveResult)                // Beginning of cvar save result flags
  LLRSKTITEM(CR_,OK),                LLRSKTITEM(CR_,FAIL),
  LLRSKTITEM(CR_,OK_PURGE),          LLRSKTITEM(CR_,OK_NOTHING_TO_DO),
  LLRSKTITEM(CR_,FAIL_PURGE),        LLRSKTITEM(CR_,FAIL_PURGE_NOT_CHANGED),
  LLRSKTITEM(CR_,FAIL_PURGE_UNKNOWN_ERROR),
  LLRSKTITEM(CR_,FAIL_NOT_SAVEABLE), LLRSKTITEM(CR_,FAIL_LOADED_NOT_MODIFIED),
  LLRSKTITEM(CR_,FAIL_ENCRYPT),      LLRSKTITEM(CR_,FAIL_COMPRESS),
LLRSKTEND                              // End of cvar save result flags
/* ========================================================================= */
// @ Variable.SetResult
// < Data:table=A table of const string/int key pairs.
// ? Returns the possible values that can be returned with the Variable.Set()
// ? function. Any other errors are thrown as an exception.
/* ------------------------------------------------------------------------- */
LLRSKTBEGIN(SetResult)                 // Beginning of cvar set result flags
  LLRSKTITEM(CVS_,OK),                 LLRSKTITEM(CVS_,OKNOTCHANGED),
  LLRSKTITEM(CVS_,NOTFOUND),           LLRSKTITEM(CVS_,NOTWRITABLE),
  LLRSKTITEM(CVS_,NOTINTEGER),         LLRSKTITEM(CVS_,NOTFLOAT),
  LLRSKTITEM(CVS_,NOTBOOLEAN),         LLRSKTITEM(CVS_,NOTUNSIGNED),
  LLRSKTITEM(CVS_,NOTPOW2),            LLRSKTITEM(CVS_,NOTALPHA),
  LLRSKTITEM(CVS_,NOTNUMERIC),         LLRSKTITEM(CVS_,NOTALPHANUMERIC),
  LLRSKTITEM(CVS_,NOTFILENAME),        LLRSKTITEM(CVS_,TRIGGERDENIED),
  LLRSKTITEM(CVS_,TRIGGEREXCEPTION),   LLRSKTITEM(CVS_,EMPTY),
  LLRSKTITEM(CVS_,NOTEMPTY),           LLRSKTITEM(CVS_,ZERO),
  LLRSKTITEM(CVS_,NOTYPESET),
LLRSKTEND                              // End of cvar set result flags
/* ========================================================================= **
** ######################################################################### **
** ## Variable.* namespace constants structure                            ## **
** ######################################################################### **
** ========================================================================= */
LLRSCONSTBEGIN                         // Variable.* namespace consts begin
  LLRSCONST(Flags),                    LLRSCONST(SaveResult),
  LLRSCONST(SetResult),
LLRSCONSTEND                           // Variable.* namespace consts end
/* ========================================================================= */
}                                      // End of Console namespace
/* == EoF =========================================================== EoF == */
