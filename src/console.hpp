/* == CONSOLE.HPP ========================================================== **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This module handles a console for the engine so information about   ## **
** ## the engine can be seen and manipulated by the developer or user.    ## **
** ## Exclusively for use in the engine's main thread only.               ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace IConsole {                   // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace IArgs::P;              using namespace IClock::P;
using namespace ICommon::P;            using namespace IConDef::P;
using namespace IConLib::P;            using namespace ICVars::P;
using namespace ICVarDef::P;           using namespace ICVarLib::P;
using namespace IError::P;             using namespace IEvtMain::P;
using namespace IFlags::P;             using namespace IFormat::P;
using namespace IFrame::P;             using namespace IGCHelper::P;
using namespace IGlFW::P;              using namespace IHelper::P;
using namespace IInterval::P;          using namespace ILog::P;
using namespace IMetadata::P;          using namespace IStd::P;
using namespace IString::P;            using namespace ISocket::P;
using namespace ISysCon::P;            using namespace ISystem::P;
using namespace ISysUtil::P;           using namespace ITime::P;
using namespace IToken::P;             using namespace IUtfCodepoint::P;
using namespace IUtfDecoder::P;        using namespace IUtfEncoder::P;
using namespace IUtil::P;
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public namespace
/* -- Public typedefs ------------------------------------------------------ */
BUILD_FLAGS(unsigned, Console,         // Console flags
  /* ----------------------------------------------------------------------- */
  CF_NONE            {ConsoleFlag[0]}, // No settings?
  CF_LOCKED          {ConsoleFlag[1]}, // Can't disable console (temporary)?
  CF_IGNOREKEY       {ConsoleFlag[2]}, // Ignore first key on show console?
  CF_AUTOSCROLL      {ConsoleFlag[3]}, // Autoscroll on message?
  CF_AUTOCOPYCVAR    {ConsoleFlag[4]}, // Automatically copy cvar on check?
  CF_INSERT          {ConsoleFlag[5]}, // Character insert mode?
  CF_ENABLED         {ConsoleFlag[6]}, // Console displayed?
  CF_IGNOREESC       {ConsoleFlag[7]}, // Ignore escape key?
  CF_LOCKEDGLOBAL    {ConsoleFlag[8]}, // Can't disable console?
  CF_BLOCKOUTPUPDATE {ConsoleFlag[9]}  // Block output position update?
);/* ----------------------------------------------------------------------- */
BUILD_FLAGS(unsigned, AutoComplete,    // Autocomplete flags classes
  /* ----------------------------------------------------------------------- */
  AC_NONE       {AutoCompleteFlag[0]}, // No autocompletion?
  AC_COMMANDS   {AutoCompleteFlag[1]}, // Autocomplete command names?
  AC_CVARS      {AutoCompleteFlag[2]}, // Autocomplete cvar names?
  /* ----------------------------------------------------------------------- */
  AC_MASK{ AC_COMMANDS | AC_CVARS }    // All flags
);/* ----------------------------------------------------------------------- */
BUILD_FLAGS(unsigned, Redraw,          // Redraw terminal or graphical console
  /* ----------------------------------------------------------------------- */
  RD_NONE             {RedrawFlag[0]}, // Redraw nothing?
  RD_TEXT             {RedrawFlag[1]}, // Redraw text console?
  RD_GRAPHICS         {RedrawFlag[2]}, // Redraw graphical console?
  /* ----------------------------------------------------------------------- */
  RD_BOTH{ RD_TEXT | RD_GRAPHICS }     // All flags
);/* ----------------------------------------------------------------------- */
MAPPACK_BUILD(Cmd, const StdString, const ConLib) // Map of commands type
/* -- Class prototype and global ------------------------------------------- */
class Console;                         // Class prototype
static Console *cConsole = nullptr;    // Pointer to global class
/* -- Class body ----------------------------------------------------------- */
class Console :                        // Members initially private
  /* -- Base classes ------------------------------------------------------- */
  GCHelper<Console>,                   // Global pointer helper
  public ConLines,                     // Console text lines list
  ConLinesConstIt,                     // Text lines forward iterator
  ConLinesConstRevIt,                  // Text lines reverse iterator
  InitHelper,                          // Initialisation helper
  public ConsoleFlags,                 // Console flags
  EvtMainRegAuto                       // Events list to register
{ /* -- Settings --------------------------------------------------- */ public:
  constexpr static const size_t
    stConCmdMinLength = 1,             // Minimum length of a console command
    stConCmdMaxLength = 255;           // Maximum length of a console command
  /* -- Private typedefs ------------------------------------------ */ private:
  using ConLineQueue = StdQueue<ConLine>; // Pending console lines
  /* -- Input -------------------------------------------------------------- */
  ConLineQueue     clqOutput;          // Console lines pending
  ConLinesConstRevIt clriPosition;     // Console output position
  StrList          slHistory;          // Console history
  StrListConstRevIt slriInputPosition; // History position
  size_t           stInputMaximum,     // Maximum no. of input lines
                   stOutputMaximum,    // Maximum no. of output lines
                   stMaxInputLine,     // Maximum no. of chars in input
                   stMaxOutputLine,    // Maximum no. of chars per output line
                   stMaxOutputLineE;   // Maximum no. of chars with ellipsis
  StdString        strConsoleBegin,    // Console input line (before cursor)
                   strConsoleEnd;      // Console input line (after cursor)
  ssize_t          sstPageLines,       // Lines to move when paging up or down
                   sstPageLinesNeg;    // As above but negative version
  RedrawFlags      rfDefault,          // Default redraw type
                   rfFlags;            // Redraw flags
  ConColour        ccTextColour;       // Console text colour
  /* -- Text mode ---------------------------------------------------------- */
  Interval         ivOutputRefresh,    // Next screen buffer update time
                   ivInputRefresh;     // Time to wait before next peek
  StdString        strStatusLeft,      // Text-mode console left status text
                   strStatusRight;     // Text-mode console right status text
  StdStringView    ssvTimeFormat;      // Default time format
  /* -- Autocomplete ------------------------------------------------------- */
  AutoCompleteFlags acFlags;           // Flags for autocomplete
  using AuComItSet        = StdSet<StdString>;
  using AuComItSetConstIt = AuComItSet::const_iterator;
  AuComItSet        acisList;          // Autocompleted strings list
  AuComItSetConstIt acisciCurrent;     // Current position iterator
  /* -- Other -------------------------------------------------------------- */
  const ConCmdStaticList &ccslInt;     // Default console cmds list
  CmdMap           cmMap;              // Console commands list
  /* -- Do clear console, clear history and reset position ----------------- */
  void DoFlush()
  { // Do clear the console output lines
    clear();
    // Reset position
    clriPosition = rbegin();
    // Clear queued messages
    ConLineQueue clqOutputNew;
    clqOutput.swap(clqOutputNew);
  }
  /* -- Reserve history items ---------------------------------------------- */
  void ReserveHistoryLines(const size_t stLines)
  { // Calculate total lines when added
    const size_t stTotal = slHistory.size() + stLines;
    // Return if we don't need to remove lines
    if(stTotal <= GetInputMaximum()) return;
    // If too many lines would be written?
    if(stLines >= GetInputMaximum()) return ClearInputHistory();
    // Iterator to find
    const StrListConstIt slciIt{ slriInputPosition.base() };
    // Lines to prune to
    const size_t stRemove = slHistory.size() - stLines;
    // Repeat...
    do
    { // If this item is not selected in the history? Erase and next
      if(slHistory.cbegin() != slciIt) { slHistory.pop_front(); continue; }
      // Now we know that this iterator is selected we can erase the rest
      slriInputPosition = StrListConstRevIt{
        slHistory.erase(slHistory.cbegin(), StdNext(slHistory.cbegin(),
          static_cast<ssize_t>((slHistory.size() - 1) - GetInputMaximum()))) };
      // Done
      break;
    } // ...Until we have cleared enough lines
    while(size() > stRemove);
  }
  /* -- Clear console line ------------------------------------------------- */
  void DoClearInput() { strConsoleBegin.clear(); strConsoleEnd.clear(); }
  /* -- Return commands list --------------------------------------- */ public:
  const CmdMap &GetCmdsList() const { return cmMap; }
  CmdMapIt GetCmdsListEnd() { return cmMap.end(); }
  /* -- Get redraw flags --------------------------------------------------- */
  RedrawFlags &GetRedrawFlags() { return rfFlags; }
  RedrawFlags &GetDefaultRedrawFlags() { return rfDefault; }
  /* -- Get input strings -------------------------------------------------- */
  StdString &GetConsoleBegin() { return strConsoleBegin; }
  StdString &GetConsoleEnd() { return strConsoleEnd; }
  /* -- Return maximum number of output history lines ---------------------- */
  size_t GetOutputMaximum() const { return stOutputMaximum; }
  /* -- Return maximum number of input history lines ----------------------- */
  size_t GetInputMaximum() const { return stInputMaximum; }
  /* -- Return information about a console command ------------------------- */
  const ConLibStatic &GetCommand(const ConCmdEnums cceId) const
    { return ccslInt[cceId]; }
  /* -- Clear console and redraw ------------------------------------------- */
  void Flush() { DoFlush(); SetRedraw(); }
  /* -- Add specified command line to history ------------------------------ */
  void AddHistory(const StdString &strCmdLine)
  { // Service room for one more input line
    ReserveHistoryLines(1);
    // Add input line to history
    slHistory.emplace_back(strCmdLine);
    // Update history to first item
    slriInputPosition = slHistory.crend();
  }
  /* -- Reset auto complete ------------------------------------------------ */
  void AutoCompleteReset()
  { // Return if already reset
    if(acisList.empty()) return;
    // Clear the auto-complete string list
    acisList.clear();
    // Set current selection to uninitialised
    acisciCurrent = acisList.cend();
  }
  /* -- AutoComplete ------------ Auto complete the word under the cursor -- */
  bool AutoComplete()
  { // Do not attempt to autocomplete if disabled
    if(acFlags == AC_NONE) return false;
    // Grab the word where the cursor is in line to autocomplete
    const size_t stBPos = strConsoleBegin.find_last_of(' '),
                 stEPos = strConsoleEnd.find(' ');
    const StdString strWord{ (stBPos == StdNPos
      ? strConsoleBegin : strConsoleBegin.substr(stBPos + 1)) +
                          (stEPos == StdNPos
      ? strConsoleEnd : strConsoleEnd.substr(0, stEPos)) };
    // If we have an existing autocomplete list?
    if(acisciCurrent != acisList.cend())
    { // Set next item and if invalid then restart
      if(++acisciCurrent == acisList.cend()) acisciCurrent = acisList.cbegin();
    } // Pressing autocomplete for the first time?
    else
    { // Clear list for new entries
      acisList.clear();
      // Start adding matching commands
      for(CmdMapConstIt cmiIt{ cmMap.lower_bound(strWord) };
                        cmiIt != cmMap.cend();
                      ++cmiIt)
      { // Get string and break if prefix doesn't match this command
        const StdString &strKey = cmiIt->first;
        if(strKey.compare(0, strWord.size(), strWord)) break;
        // Insert command into list. It HAS to copy the full string incase the
        // specified command is unregistered whilst enumerating.
        acisList.emplace(strKey);
      } // Start adding matching cvars
      for(CVarMapConstIt cvmiIt{
            cCVars->CVarsGetVarList().lower_bound(strWord) };
                         cvmiIt != cCVars->CVarsGetVarListEnd();
                       ++cvmiIt)
      { // Get string and break if prefix doesn't match this command
        const StdString &strKey = cvmiIt->first;
        if(strKey.compare(0, strWord.size(), strWord)) break;
        // Insert cvar into list. It HAS to copy the full string incase the
        // specified cvar is unregistered whilst enumerating.
        acisList.emplace(strKey);
      } // Set first item in autocompleted list and if no entries?
      acisciCurrent = acisList.cbegin();
      if(acisciCurrent == acisList.cend()) return false;
    } // Get reference name of item and return failed if comparison failed
    const StdString &strKey = *acisciCurrent;
    // We found the word so now we need to replace it with the actual command.
    strConsoleBegin = stBPos == StdNPos ?
      strKey : StrAppend(strConsoleBegin.substr(0, stBPos + 1), strKey);
    if(stEPos == StdNPos) strConsoleEnd.clear();
    else strConsoleEnd = strConsoleEnd.substr(stEPos);
    // Redraw console and return success
    SetRedraw();
    return true;
  }
  /* -- Return text input -------------------------------------------------- */
  bool InputEmpty() const
    { return strConsoleBegin.empty() && strConsoleEnd.empty(); }
  bool InputNotEmpty() const { return !InputEmpty(); }
  /* -- Return text input -------------------------------------------------- */
  StdString InputText() { return StrAppend(strConsoleBegin, strConsoleEnd); }
  /* -- OnExecute event ------------------------ Execute inputted command -- */
  void Execute()
  { // Do not proceed further if no text is inputted
    if(InputEmpty()) return;
    // Build command by appending text before and after the cursor.
    const StdString strCmd{ InputText() };
    // Clear current text input now we have it here
    DoClearInput();
    // Split command-line into arguments and process them if not empty
    if(const Args aList{ strCmd }) ExecuteArguments(strCmd, aList);
  }
  /* -- OnCharPress --------------------------- Console character pressed -- */
  void OnCharPress(const UtfCodepoint utcChar)
  { // Ignore first key? Ignore it
    if(FlagIsSet(CF_IGNOREKEY)) return FlagClear(CF_IGNOREKEY);
    // Insert character if insert mode is on
    if(FlagIsSet(CF_INSERT)) AddInputChar(utcChar);
    // Repalce character in input buffer
    else ReplaceInputChar(utcChar);
    // Reset autocomplete
    AutoCompleteReset();
  }
  /* -- OnForceRedraw ------------------- Force a terminal display update -- */
  void OnForceRedraw(const EvtMainEvent&)
    { SetRedraw(); ivOutputRefresh.CISync(); }
  /* -- OnKeyPress ---------------------------------- Console key pressed -- */
  void OnKeyPress(const int iKey, const int iAction, const int iMods)
  { // Key released? Ignore
    if(iAction == GLFW_RELEASE) return;
    // Control key, which key?
    if(iMods & GLFW_MOD_CONTROL) switch(iKey)
    { // Test keys with control held
      case GLFW_KEY_C: break;
      case GLFW_KEY_V: break;
      case GLFW_KEY_PAGE_UP: MoveLogPageUp(); return;
      case GLFW_KEY_PAGE_DOWN: MoveLogPageDown(); return;
      case GLFW_KEY_HOME: MoveLogHome(); return;
      case GLFW_KEY_END: MoveLogEnd(); return;
#if defined(MACOS) // Because MacOS keyboards don't have an 'insert' key.
      case GLFW_KEY_DELETE: ToggleCursorMode(); return;
#endif
      // Unknown key (ignore)
      default: return;
    } // Normal key, which key?
    switch(iKey)
    { // Test keys with no modifiers held
      case GLFW_KEY_PAGE_UP: MoveLogUp(); return;
      case GLFW_KEY_PAGE_DOWN: MoveLogDown(); return;
      case GLFW_KEY_HOME: CursorHome(); break;
      case GLFW_KEY_END: CursorEnd(); break;
      case GLFW_KEY_BACKSPACE: PopInputBeforeCursor(); break;
      case GLFW_KEY_DELETE: PopInputAfterCursor(); break;
      case GLFW_KEY_UP: HistoryMoveBack(); break;
      case GLFW_KEY_DOWN: HistoryMoveForward(); break;
      case GLFW_KEY_ESCAPE: ClearInput(); break;
      case GLFW_KEY_LEFT: CursorLeft(); break;
      case GLFW_KEY_RIGHT: CursorRight(); break;
      case GLFW_KEY_ENTER: Execute(); break;
      case GLFW_KEY_TAB: AutoComplete(); return;
      case GLFW_KEY_INSERT: ToggleCursorMode(); return;
      // Unknown key (ignore)
      default: return;
    } // Reset autocomplete
    AutoCompleteReset();
  }
  /* -- Pop the back of the before cursor string --------------------------- */
  void PopInputBeforeCursor()
    { if(UtfPopBack(strConsoleBegin)) SetRedraw(); }
  /* -- Pop the front the after cursor string ------------------------------ */
  void PopInputAfterCursor()
    { if(UtfPopFront(strConsoleEnd)) SetRedraw(); }
  /* -- Move cursor left --------------------------------------------------- */
  void CursorLeft()
    { if(UtfMoveBackToFront(strConsoleBegin, strConsoleEnd)) SetRedraw(); }
  /* -- Move cursor right -------------------------------------------------- */
  void CursorRight()
    { if(UtfMoveFrontToBack(strConsoleEnd, strConsoleBegin)) SetRedraw(); }
  /* -- Move cursor to beginning of line ----------------------------------- */
  void CursorHome()
  { // Ignore if no end text
    if(strConsoleBegin.empty()) return;
    // Prepend before cursor text to after cursor text and clear before text
    strConsoleEnd.swap(strConsoleBegin);
    strConsoleEnd += strConsoleBegin;
    strConsoleBegin.clear();
    // Redraw the buffer, it changed
    SetRedraw();
  }
  /* -- Move cursor to end of line ----------------------------------------- */
  void CursorEnd()
  { // Ignore if no end text
    if(strConsoleEnd.empty()) return;
    // Set beginning of text to end of text and clear after cursor text
    strConsoleBegin += strConsoleEnd;
    strConsoleEnd.clear();
    // Redraw the buffer, it changed
    SetRedraw();
  }
  /* -- Scroll to the specified text in console backlog -------------------- */
  bool FindText(const StdString &strWhat)
  { // Return if we find the specified text where the viewer is viewing
    if(empty() || clriPosition == crend()) return false;
    // Find string in list and return if not found
    const ConLinesConstRevIt clcriIt{
      StdFindIf(seq, StdNext(clriPosition), crend(),
        [&strWhat](const ConLine &clLine)->bool
          { return clLine.strLine.find(strWhat) != StdNPos; }) };
    if(clcriIt == crend()) return false;
    // Set position where we found it
    clriPosition = clcriIt;
    // Redraw the console
    SetRedraw();
    // Block the execute function from updating the output position
    FlagSet(CF_BLOCKOUTPUPDATE);
    // We're done
    return true;
  }
  /* -- Move log by a certain amount --------------------------------------- */
  void MoveLogPage(const ConLinesConstRevIt &clriBegin,
    const ConLinesConstRevIt &clriEnd, const ConLinesConstRevIt &clriReset,
    const ssize_t sstAmount, const ssize_t sstMove)
  { // Ignore if already at reset position
    if(clriPosition == clriReset) return;
    // Redrawing
    SetRedraw();
    // If we can advance that far? distance should always return positive
    // value since we're moving forwards
    if(distance(clriBegin, clriEnd) < sstAmount) clriPosition = clriReset;
    // Can safely advance forwards
    else StdAdvance(clriPosition, sstMove);
  }
  /* -- Functions to move the active console line -------------------------- */
  void MoveLogHome()
    { if(clriPosition != crend()){ SetRedraw(); clriPosition = crend(); } }
  void MoveLogEnd()
    { if(clriPosition != crbegin()){ SetRedraw(); clriPosition = crbegin(); }}
  void MoveLogUp()
    { if(clriPosition != crend()){ SetRedraw(); ++clriPosition; }}
  void MoveLogDown()
    { if(clriPosition != crbegin()){ SetRedraw(); --clriPosition; }}
  void MoveLogPageUp()
    { MoveLogPage(clriPosition, crend(), crend(),
        sstPageLines, sstPageLines); }
  void MoveLogPageDown()
    { MoveLogPage(crbegin(), clriPosition, crbegin(),
        sstPageLines, sstPageLinesNeg); }
  /* -- Set console input -------------------------------------------------- */
  void SetInput(const StdString &strInput)
  { // Set requested line
    strConsoleBegin = strInput;
    strConsoleEnd.clear();
    // Redraw the buffer, it changed
    SetRedraw();
  }
  /* -- Set input buffer of specified cvar --------------------------------- */
  void SetVarInput(const StdString &strVar)
  { // Return if the cvar doesn't exist
    const CVarMapConstIt cvmcMapIt{ cCVars->CVarsFindVarConst(strVar) };
    if(cvmcMapIt == cCVars->CVarsGetVarListEnd())
      return ConsoleAddLine("No such cvar!");
    // Get cvar item data and copy it to input buffer
    const CVarItem &cviItem = cvmcMapIt->second;
    SetInput(StrFormat("$ \"$\"",
      cviItem.CVarGetVar(), cviItem.CVarGetValue()));
  }
  /* -- OnLastItem event ---------------------- Selects last console item -- */
  void HistoryMoveBack()
  { // Ignore if no history lines or there is text after the cursor
    if(slHistory.empty() || !strConsoleEnd.empty()) return;
    // Set last typed item if not initialised
    if(slriInputPosition == slHistory.crend())
      slriInputPosition = slHistory.crbegin();
    // Move back towards beginning of list if we can
    else if(StdNext(slriInputPosition) != slHistory.crend())
      ++slriInputPosition;
    // Set new input
    SetInput(*slriInputPosition);
  }
  /* -- OnNextItem event --------------------- Selects ntext console item -- */
  void HistoryMoveForward()
  { // Ignore if no history lines, history not initialised or there is text
    // after the cursor
    if(slHistory.empty() || !strConsoleEnd.empty() ||
       slriInputPosition == slHistory.crend()) return;
    // Move forward towards end if we can
    if(slriInputPosition != slHistory.crbegin()) --slriInputPosition;
    // Set line from history
    SetInput(*slriInputPosition);
  }
  /* -- Clear console input history ---------------------------------------- */
  void ClearInputHistory()
  { // Clear history list
    slHistory.clear();
    // No history selected
    slriInputPosition = slHistory.crend();
  }
  /* -- Clear console input history and return size ------------------------ */
  size_t ClearInputHistoryReturnSize()
  { // Record number of lines in input history
    const size_t stLines = slHistory.size();
    // Clear history list
    ClearInputHistory();
    // Return items cleared
    return stLines;
  }
  /* -- Clear console line ------------------------------------------------- */
  void ClearInput()
  { // Clear text before and after cursor
    DoClearInput();
    // Redraw the buffer, it changed
    SetRedraw();
  }
  /* -- Input manipulation ------------------------------------------------- */
  void AddInputChar(const UtfCodepoint utcChar)
  { // Make sure line is under max characters
    if(strConsoleBegin.size() + strConsoleEnd.size() >= stMaxInputLine) return;
    // Encode character to utf-8
    UtfAppend(utcChar, strConsoleBegin);
    // Redraw the buffer, it changed
    SetRedraw();
  }
  /* -- Input manipulation ------------------------------------------------- */
  void ReplaceInputChar(const UtfCodepoint utcChar)
  { // Add character if we are at the end of the line input
    if(strConsoleEnd.empty()) return AddInputChar(utcChar);
    // Encode character to utf-8
    UtfAppend(utcChar, strConsoleBegin);
    // Remove character from beginning of end of line input
    UtfPopFront(strConsoleEnd);
    // Redraw the buffer, it changed
    SetRedraw();
  }
  /* -- Toggle insert and overwrite mode ----------------------------------- */
  void ToggleCursorMode()
  { // Toggle cursor mode
    FlagToggle(CF_INSERT);
    // Tell SysCon that the cursor changed if needed and return
    cSystem->SetCursorMode(FlagIsSet(CF_INSERT));
  }
  /* -- Returns if the console should be visible --------------------------- */
  bool IsVisible() { return FlagIsSet(CF_ENABLED); }
  bool IsNotVisible() { return !IsVisible(); }
  /* -- Sets redraw flag so the buffer is redrawn -------------------------- */
  void SetRedraw()
    { GetRedrawFlags().FlagReset(GetDefaultRedrawFlags().FlagIsSet(RD_TEXT) ||
        IsVisible() ? GetDefaultRedrawFlags() : RD_NONE); }
  /* -- Returns if we should be hiding the graphical console --------------- */
  bool IsHidingGraphicalConsole()
    { return cMetadata->MetadataIsTextMode() &&
             !cCVars->CVarsGetInternal<bool>(CON_GCWTERM); }
  /* -- Force hide the console --------------------------------------------- */
  void HideConsole() { FlagClear(CF_ENABLED); }
  /* -- Do Set Console status ---------------------------------------------- */
  bool SetVisible(const bool bState)
  { // Graphical console not allowed?
    if(IsHidingGraphicalConsole())
    { // Log message return true to block handling the key
      cLog->LogDebugExSafe(
        "Console visibility cannot be set to $ as graphical console locked.",
          StrFromBoolTF(bState));
      return true;
    } // Can't change state?
    else if(FlagIsSet(CF_LOCKED))
      cLog->LogDebugExSafe(
        "Console visibility cannot be set to $ because it is locked.",
          StrFromBoolTF(bState));
    // Enabling and not enabled?
    else if(bState && IsNotVisible())
    { // Set console enabled and redraw the buffer
      FlagSet(CF_ENABLED);
      // Log that the console has been enabled
      cLog->LogDebugSafe("Console visibility enabled.");
      // Redraw console
      SetRedraw();
      // Success
      return true;
    } // Disabled and not disabled?
    else if(!bState && IsVisible())
    { // Set console disabled and clear redraw flag
      HideConsole();
      // Log that the console has been disabled
      cLog->LogDebugSafe("Console visibility disabled.");
    } // Nothing changed? Log the request
    else cLog->LogDebugExSafe("Console visibility already $.",
      StrFromBoolTF(bState));
    // Don't redraw
    return false;
  }
  /* -- Execute arguments list --------------------------------------------- */
  void ExecuteArguments(const StdString &strCmd, const Args &aList)
  { // Get var or command name
    const StdString &strVarOrCmd = aList.front();
    if(strVarOrCmd.empty()) return;
    // Get if we're already at the bottom of the log
    const bool bAtBottom = clriPosition == rbegin();
    // Make sure that all lines are processed immediately
    while(!clqOutput.empty())
    { // Move item into main console render buffer
      emplace_back(StdMove(clqOutput.front()));
      // remove the old item
      clqOutput.pop();
    } // Dump whole input to log
    push_back({ cLog->CCDeltaToDouble(),
      COLOUR_YELLOW, StrAppend('>', strCmd) });
    // Add command to input history
    AddHistory(strCmd);
    // Find console callback function and function not found?
    const CmdMapConstIt cmciIt{ cmMap.find(strVarOrCmd) };
    if(cmciIt == cmMap.cend())
    { // Output string
      StdOStringStream osS;
      // If the cvar exists?
      const CVarMapIt cvmMapIt{ cCVars->CVarsFindVar(strVarOrCmd) };
      if(cvmMapIt != cCVars->CVarsGetVarListEnd())
      { // Resulting message
        osS << "Variable '" << strVarOrCmd << "' ";
        // No value specified?
        if(aList.size() <= 1)
        { // Show current value of variable
          osS << "is currently " << cCVars->CVarsGetReadableValue(cvmMapIt)
              << '!';
          // Copy it to clipboard if requested
          if(FlagIsSet(CF_AUTOCOPYCVAR))
            cGlFW->WinSetClipboardString(StrFormat("$ \"$\"",
              strVarOrCmd, cCVars->CVarsGetStrIt(cvmMapIt)));
        } // Else set item and get return value
        else switch(aList[1] == "~" ?
          cCVars->CVarsResetIt(cvmMapIt, PCONSOLE, CCF_NOTHING) :
          cCVars->CVarsSetIt(cvmMapIt, aList[1], PCONSOLE, CCF_NOTHING))
        { // Success? Show new value of variable
          case CVS_OK:
            osS << "is now " << cCVars->CVarsGetReadableValue(cvmMapIt)
                << '!'; break;
          // Success. Show result
          case CVS_OKNOTCHANGED: osS << "not changed!"; break;
          // Cvar not found (THIS SHOULDNT HAPPEN!!!)
          case CVS_NOTFOUND: osS << "not found!"; break;
          // Not writable
          case CVS_NOTWRITABLE: osS << "is read-only!"; break;
          // Invalid filename
          case CVS_NOTFILENAME: osS << "is an invalid filename!"; break;
          // Invalid integer
          case CVS_NOTINTEGER: osS << "must be an integer!"; break;
          // Invalid double
          case CVS_NOTFLOAT: osS << "must be a float!"; break;
          // Invalid boolean
          case CVS_NOTBOOLEAN: osS << "must be a boolean!"; break;
          // Not greater or equal than zero
          case CVS_NOTUNSIGNED: osS << "must be equal or over zero!"; break;
          // Not power of two
          case CVS_NOTPOW2: osS << "must be power of two!"; break;
          // Must only contain letters
          case CVS_NOTALPHA: osS << "must contain only letters!"; break;
          // Must only contain digits
          case CVS_NOTNUMERIC: osS << "must contain only digits!"; break;
          // Must only contain letters or digits
          case CVS_NOTALPHANUMERIC:
            osS << "must contain only alphanumeric characters!"; break;
          // Trigger denied
          case CVS_TRIGGERDENIED: osS << "could not be updated!"; break;
          // exception in trigger
          case CVS_TRIGGEREXCEPTION:
            osS << "not set due to exception! "
                << cCVars->CVarsGetCBError(); break;
          // String empty
          case CVS_EMPTY: osS << "must not be empty!"; break;
          // String not empty
          case CVS_NOTEMPTY: osS << "must be empty!"; break;
          // Integer is zero
          case CVS_ZERO: osS << "must not be zero!"; break;
          // No type is set
          case CVS_NOTYPESET: osS << "not set due to unknown type!"; break;
          // Unknown error
          default: osS << "not set due to unknown error!"; break;
        }
      } // Try to set initial var if it exists
      else if(cCVars->CVarsIsInitialVarExist(strVarOrCmd))
      { // Resulting message
        osS << "Persistent variable '" << strVarOrCmd << "' ";
        // No value specified?
        if(aList.size() <= 1)
        { // Write that it is persistant
          osS << "exists!";
          // Copy to clipboard
          if(FlagIsSet(CF_AUTOCOPYCVAR))
            cGlFW->WinSetClipboardString(StrFormat("$ \"$\"",
              strVarOrCmd, cCVars->CVarsGetInitialVar(strVarOrCmd)));
        } // Set the value and say if it worked
        else if(cCVars->CVarsSetExistingInitialVar(strVarOrCmd, aList[1]))
          osS << "was set to '" << aList[1] << "'!";
        // Not changed
        else osS << "was not changed!";
      } // Cvar doesn't exist
      else osS << "Bad command or cvar name!";
      // Write result
      ConsoleAddLine(osS.str());
    } // Command found?
    else
    { // Get data structure and check if enough parameters specified
      const ConLib &clData = cmciIt->second;
      if(clData.uMinimum && aList.size() < clData.uMinimum)
        ConsoleAddLine("Required parameter missing!");
      else if(clData.uMaximum && aList.size() > clData.uMaximum)
        ConsoleAddLine("Too many parameters!");
      // Enough parameters so capture exceptions so we can't halt execution
      else try { clData.ccfFunc(aList); }
      // exception did occur
      catch(const StdException &eReason)
      { // Print the output in the console
        ConsoleAddLineA("Console CB failed! > ", eReason);
        // Force the console to be shown because the callback might have
        // hidden the console
        SetVisible(true);
        // Force scroll to bottom
        clriPosition = rbegin();
      } // Carry on executing as normal
    } // Remove update block flag if set
    if(FlagIsSet(CF_BLOCKOUTPUPDATE)) FlagClear(CF_BLOCKOUTPUPDATE);
    // Were we already at the bottom or should we auto-scroll?
    else if(bAtBottom || FlagIsSet(CF_AUTOSCROLL))
    { // Autoscroll to bottom enabled? Scroll to bottom
      clriPosition = rbegin();
      // Set console to redraw for input text at least
      SetRedraw();
    }
  }
  /* -- Process queued console lines --------------------------------------- */
  void MoveQueuedLines()
  { // If there are console lines in the queue?
    if(clqOutput.empty()) return;
    // Stagger the queue to the output buffer but enough so it completes fast
    // and compensates for a growing queue. At minimum the number of elements
    // or the most of half of the number of elements or five.
    size_t stLines =
      UtilMinimum(clqOutput.size(), UtilMaximum(clqOutput.size() / 4,
        static_cast<size_t>(5)));
    // Calculate total lines
    const size_t stTotal = size() + stLines;
    // If writing this many lines wouldn't fit in the log, then the log needs
    // pruning.
    if(stTotal > GetOutputMaximum())
    { // If not too many lines would be written?
      if(stLines < GetOutputMaximum())
      { // Iterator to find
        const ConLinesConstIt clciIt{ clriPosition.base() };
        // Lines to prune to
        const size_t stRemove = size() - stLines;
        // Repeat...
        do
        { // If this item is not selected in the output history? Erase and next
          if(cbegin() != clciIt) { pop_front(); continue; }
          // Get items remaining to remove
          clriPosition = ConLinesConstRevIt{ erase(cbegin(),
            StdNext(cbegin(), static_cast<ssize_t>(size() - stRemove))) };
          // Done
          break;
        } // ...Until we have cleared enough lines
        while(size() > stRemove);
      } // Too many lines would be written
      else
      { // Clear all lines
        clear();
        // Reset scroll position
        clriPosition = rbegin();
      }
    } // Get if we're at the bottom of the log
    const bool bAtBottom = clriPosition == rbegin();
    // Repeat...
    do
    { // Move item into main console render buffer
      emplace_back(StdMove(clqOutput.front()));
      // remove the old item
      clqOutput.pop();
    } // ...until we've moved enough lines
    while(--stLines);
    // Auto scroll enabled or were already at the bottom of log? Set the log
    // to the bottom.
    if(FlagIsSet(CF_AUTOSCROLL) || bAtBottom) clriPosition = rbegin();
    // Redraw the buffer, it changed
    SetRedraw();
  }
  /* -- SetRedraw -------------------------------------------------- */ public:
  void SetRedrawIfEnabled() { if(IsVisible()) SetRedraw(); }
  /* -- Get console lines -------------------------------------------------- */
  size_t GetOutputCount() { return size(); }
  size_t GetInputCount() { return slHistory.size(); }
  /* -- Get buffer position ------------------------------------------------ */
  ConLinesConstRevIt GetConBufPos() const { return clriPosition; }
  ConLinesConstRevIt GetConBufPosEnd() { return rend(); }
  /* -- Set console input status bar (left and right) ---------------------- */
  void SetStatusLeft(const StdStringView &ssvValue)
    { strStatusLeft = ssvValue; }
  void SetStatusRight(const StdStringView &ssvValue)
    { strStatusRight = ssvValue; }
  /* -- Clear both statuses ------------------------------------------------ */
  void ConsoleClearStatus()
  { // Clear left if empty
    if(!strStatusLeft.empty())
    { // Clear left and right side text
      strStatusLeft.clear();
      strStatusRight.clear();
    } // Left text already empty so clear right status if empty
    else if(!strStatusRight.empty()) strStatusRight.clear();
    // Nothing changed
    else return;
    // Redrawing screen again
    SetRedraw();
  }
  /* -- Tick for stdout render --------------------------------------------- */
  void ConsoleFlushToTerminal()
  { // Return if no data
    if(clqOutput.empty()) return;
    // Setup output
    StdWcOut << StdIOSFixed << StdIOSSetPrecision(6)
             << StdIOSSetFillWc(static_cast<wchar_t>('0'))
             << StdIOSLeft << StdIOSSetWidth(0);
    // Get next item
    NextLine: const ConLine &clLine = clqOutput.front();
    // Start writing initial part of output
    StdWcOut <<
      // Add bold ANSI on anything but windows
#if !defined(WINDOWS)
      "\x1b[1m"
#endif
      // Write the time the console line was submitted
      "[" << clLine.dTime << "]<O> ";
    // Scan text as UTF-8
    UtfDecoder udLine{ clLine.strLine };
    // Get next character
    NextChar: switch(const UtfCodepoint utcChar = udLine.UtfNext())
    { // Carriage return or space char? Restore position and return no wrap
      case '\n': StdWcOut << StdIOSWEndLine; goto NextChar;
      // Other control character?
      case '\r':
      { // Set to global print control function
        FormatPrintControl(udLine, false,
#if defined(WINDOWS)
          [](const unsigned) { /* SetFace */ },
          []() { /* PushFace */ },
          []() { /* ResetFace */ },
          [](const unsigned) { /* SetOutline */ },
          []() { /* PushOutline */ },
          []() { /* ResetOutline */ },
#else
          [](const unsigned) { /* SetFace */ },
          []() { StdWcOut << "\x1b[3m"; },
          []() { StdWcOut << "\x1b[23m"; },
          [](const unsigned) { /* SetOutline */ },
          []() { StdWcOut << "\x1b[4m"; },
          []() { StdWcOut << "\x1b[24m"; },
#endif
          [](const unsigned) { /* SetTexture */ });
        // Finished
        goto NextChar;
      } // Other character?
      default: StdWcOut << static_cast<wchar_t>(utcChar); goto NextChar;
      // Finished
      case '\0': break;
    } // Finished so remove attributes in terminal if set
#if !defined(WINDOWS)
    FormatHandleFinish(
      [](){ StdWcOut << "\x1b[23m"; },
      [](){ StdWcOut << "\x1b[24m"; });
#endif
    // Remove bold and end the line flushing the buffer
    StdWcOut << "\x1b[22m" << StdIOSWEndLine;
    // remove the old item
    clqOutput.pop();
    // Goto next line if there are no lines left
    if(!clqOutput.empty()) goto NextLine;
  }
  /* -- Tick for bot render ------------------------------------------------ */
  void ConsoleFlushToLog()
  { // Process queued console log lines
    MoveQueuedLines();
    // If thread delay enabled and input polling interval ready to poll?
    if(cFrame->FrameGetDelay() != 0.0 || ivInputRefresh.CIIsTrigger())
    {  // Loop forever until no more keys are pressed
      for(int iKey, iMods;;) switch(cSystem->GetKey(iKey, iMods))
      { // No key is pressed (ignore)
        case SysCon::KT_NONE: goto Done;
        // A key was pressed?
        case SysCon::KT_KEY:
          // Send it to the key press handler
          OnKeyPress(iKey, GLFW_PRESS, iMods);
          // Try more keys
          continue;
        // A scan code was pressed?
        case SysCon::KT_CHAR:
          // Send it to the key character handler
          OnCharPress(static_cast<unsigned>(iKey));
          // Try more keys
          continue;
        // No key is pressed but a reset was requested?
        case SysCon::KT_RESET:
          // Set to redraw entire screen
          ivOutputRefresh.CISync();
          rfFlags.FlagSet(RD_TEXT);
          // Break the for loop
          goto Done;
        // Unknown command (ignore)
        default: break;
      } // Only clean way to double-break without extra vars or functions
      Done:;
    } // Status update elapsed?
    if(ivOutputRefresh.CIIsTrigger())
    { // Update memory and cpu status
      cSystem->UpdateMemoryUsageData();
      cSystem->SysUpdateCPUUsage();
      // Redraw title
      cSystem->RedrawTitleBar(StrFormat("CPU:$$$%$  FPS:$  MEM:$  NET:$  UP:$",
        StdIOSFixed, StdIOSSetPrecision(1), cSystem->CPUUsage(),
        StdIOSSetPrecision(0), cFrame->FrameGetFPS(),
        StrToBytes(cSystem->RAMProcUse(), 0), cSockets->astConnected.load(),
        TimeToShortDuration(cLog->CCDeltaToDouble(), 0)),
        cmSys.ClockFormatTime(ssvTimeFormat.data()));
      // Not redrawing?
      if(GetRedrawFlags().FlagIsClear(RD_TEXT))
      { // Redraw status if imput empty. Input redraw handled elseware.
        if(InputEmpty())
          cSystem->RedrawStatusBar(strStatusLeft, strStatusRight);
        // Commit and return buffer
        return cSystem->CommitBuffer();
      }
    } // Done if not redrawing
    else if(rfFlags.FlagIsClear(RD_TEXT)) return;
    // Reset redraw flag as we're about to draw
    rfFlags.FlagClear(RD_TEXT);
    // Redraw the main text buffer
    cSystem->RedrawBuffer(*this, clriPosition);
    // If no text is inputted? Redraw customised status bar
    if(InputEmpty()) cSystem->RedrawStatusBar(strStatusLeft, strStatusRight);
    // Text inputted so redraw input bar
    else cSystem->RedrawInputBar(strConsoleBegin, strConsoleEnd);
    // Commit buffer if we need to commit
    cSystem->CommitBuffer();
  }
  /* -- Copy all console lines to log -------------------------------------- */
  size_t ToLog() const
  { // Write all console lines to log and return lines in buffer
    for(const ConLine &clItem : *this) cLog->LogNLCDebugSafe(clItem.strLine);
    return size();
  }
  /* -- Command exists? ---------------------------------------------------- */
  bool CommandIsRegistered(const StdStringView &ssvName) const
    { return cmMap.contains(ssvName); }
  /* -- Check that the console variable name is valid ---------------------- */
  template<class StrType>
    requires StdIsString<StrType>
  bool IsValidConsoleCommandName(const StrType &strName) const
  { // Return true if length is over or equal minimum allowed and length is
    // under or equal maximum allowed and first character is valid and the rest
    // of the characters are valid.
    return strName.size() >= stConCmdMinLength &&
      strName.size() <= stConCmdMaxLength &&
      StdIsAlpha(strName.front()) &&
      StdFindIf(par_unseq, StdNext(strName.cbegin()), strName.cend(),
        [](const char cC) { return StdIsNotAlnum(cC) && cC != '_'; })
          == strName.cend();
  }
  /* -- Register console command ------------------------------------------- */
  template<class StrType>
    requires StdIsString<StrType>
  CmdMapIt RegisterCommand(const StrType &strName, const unsigned uMin,
    const unsigned uMax, const ConCbFunc &ccfFunc)
  { // Insert trusted command into commands list. Have to convert to string if
    // it is a string_view.
    if constexpr(StdIsSame<StrType, StdStringView>)
      return cmMap.insert({ StdString{ strName },
        { StdString{ strName }, uMin, uMax, CFL_BASIC, ccfFunc } }).first;
    // If it is a normal string then insert as is
    else return cmMap.insert({ strName,
      { strName, uMin, uMax, CFL_BASIC, ccfFunc } }).first;
  }
  /* -- Unregister console command ----------------------------------------- */
  void UnregisterCommand(const CmdMapIt &cmiIt) { cmMap.erase(cmiIt); }
  /* -- Add line as string with specified text colour ---------------------- */
  void ConsoleAddLine(const ConColour ccColour, const StdStringView &ssvText)
  { // Tokenise lines into a list limited by the maximum number of lines.
    if(const TokenList tlLines{ ssvText, cCommon->CommonLf(),
      GetOutputMaximum() })
    { // Add all the lines to the output queue
      const double dTime = cLog->CCDeltaToDouble();
      for(const StdStringView &ssvLine : tlLines)
      { // Move the line across if it is long enough
        if(ssvLine.size() <= stMaxOutputLine)
          clqOutput.push({ dTime, ccColour, StdString{ ssvLine } });
        // Push a truncated line
        else clqOutput.push({ dTime, ccColour,
          StrAppend(ssvLine.substr(0, stMaxOutputLineE),
            cCommon->CommonEllipsis()) });
      }
    }
  }
  /* -- Add line as string with default text colour ------------------- */
  void ConsoleAddLine(const StdString &strText)
    { ConsoleAddLine(ccTextColour, strText); }
  /* -- Formatted console output ------------------------------------------- */
  template<typename StrType, typename ...VarArgs>
    void ConsoleAddLineF(StrType &&strFormat, VarArgs &&...vaArgs)
  { ConsoleAddLine(StrFormat(StdForward<StrType>(strFormat),
                             StdForward<VarArgs>(vaArgs)...)); }
  /* -- Formatted console output with colour ------------------------------- */
  template<typename StrType, typename ...VarArgs>
  void ConsoleAddLineF(const ConColour ccColour, StrType &&strFormat,
    VarArgs &&...vaArgs)
  { ConsoleAddLine(ccColour, StrFormat(StdForward<StrType>(strFormat),
                                       StdForward<VarArgs>(vaArgs)...)); }
  /* -- Formatted console output using StrAppend() ------------------------- */
  template<typename ...VarArgs>
    void ConsoleAddLineAC(const ConColour ccColour, VarArgs &&...vaArgs)
      { ConsoleAddLine(ccColour, StrAppend(StdForward<VarArgs>(vaArgs)...)); }
  template<typename ...VarArgs>
    void ConsoleAddLineA(VarArgs &&...vaArgs)
      { ConsoleAddLineAC(ccTextColour, StdForward<VarArgs>(vaArgs)...); }
  /* -- Print version information ------------------------------------------ */
  void PrintVersion()
  { // Show engine version
    ConsoleAddLineF(
      "$ ($) version $.$.$ build $ for $.\n"
      "Compiled $ using $ version $.\n"
      "Copyright \xC2\xA9 $, 2006-$. All Rights Reserved.",
      cSystem->ENGName(), cSystem->ENGBuildType(), cSystem->ENGMajor(),
      cSystem->ENGMinor(), cSystem->ENGBuild(), cSystem->ENGRevision(),
      cSystem->ENGTarget(), cSystem->ENGCompiled(), cSystem->ENGCompiler(),
      cSystem->ENGCompVer(), cSystem->ENGAuthor(),
      cmSys.ClockFormatTime("%Y"));
    // Add disclaimer that the author of the engine disclaims all liability for
    // guest software actions and user usage.
    ConsoleAddLine(COLOUR_RED, "Disclaimer: This scripting ENGINE is designed "
      "ONLY for legitimate and lawful multimedia solutions and is provided AS "
      "IS with ZERO warranty. It also contains very strong cryptographic "
      "technologies which might not be allowed to be imported in your "
      "country. By using this software, whether you are the GUEST author or "
      "the END user, you accept that the ENGINE author and ALL the authors of "
      "ALL the components listed in the 'credits' command output disclaim ALL "
      "liability for how the GUEST author or the END user chooses to use this "
      "software.");
    // Write guest info in a different colour
    ConsoleAddLineF(COLOUR_GREEN, "Guest is $ ($) version $ by $.",
      cMetadata->MetadataGetTitle(), cMetadata->MetadataGetShortTitle(),
      cMetadata->MetadataGetVersion(), cMetadata->MetadataGetAuthor());
    // Get optional variables
    if(!cMetadata->MetadataGetCopyright().empty())
      ConsoleAddLineAC(COLOUR_GREEN,
        cMetadata->MetadataGetCopyright(), '.');
    if(!cMetadata->MetadataGetDescription().empty())
      ConsoleAddLineAC(COLOUR_GREEN,
        cMetadata->MetadataGetDescription(), '.');
    if(!cMetadata->MetadataGetWebsite().empty())
      ConsoleAddLineF(COLOUR_GREEN, "Visit $ for more info, help and updates.",
        cMetadata->MetadataGetWebsite());
  }
  /* -- Print a string using textures -------------------------------------- */
  void ConsoleInit()
  { // Class intiialised
    IHInitialise();
    // Log progress
    cLog->LogDebugExSafe("Console initialising with $ built-in commands...",
      ccslInt.size());
    // Reset cursor position
    clriPosition = rbegin();
    // Using text mode? Reset text flag
    if(cMetadata->MetadataIsTextMode())
      GetDefaultRedrawFlags().FlagReset(RD_TEXT);
    // Redraw the console
    SetRedraw();
    // Initially shown and not closable
    FlagSet(CF_LOCKED | CF_ENABLED | CF_INSERT);
    // Show version information
    PrintVersion();
    // Iterate each item and register command if required core flags match
    for(const ConLibStatic &clCmd : ccslInt)
      if(cMetadata->MetadataIsCoreFlagsHave(clCmd.cfcRequired))
        RegisterCommand(clCmd.strName, clCmd.uMinimum,
          clCmd.uMaximum, clCmd.ccfFunc);
      // Write in log to say we skipped registration of this command
      else cLog->LogDebugExSafe(
        "Console ignoring registration of command '$'.", clCmd.strName);
    // Say how many commands we registered
    cLog->LogInfoExSafe("Console initialised with $ of $ built-in commands.",
      cmMap.size(), ccslInt.size());
  }
  /* -- DeInit ------------------------------------------------------------- */
  void ConsoleDeInit()
  { // Ignore if already deinitialised
    if(IHNotDeInitialise()) return;
    // Log progress
    cLog->LogDebugSafe("Console deinitialising...");
    // Initially shown and not closable. All other flags removed.
    FlagReset(CF_LOCKED | CF_ENABLED | CF_INSERT);
    // If commands registered?
    switch(const size_t stCount = cmMap.size())
    { // Impossible?
      case 0: break;
      // Anything else?
      default:
        // Remove all commands quickly and report it
        cLog->LogDebugExSafe("Console flushing $ commands...", stCount);
        cmMap.clear();
        cLog->LogDebugExSafe("Console flushed $ commands.", stCount);
        // Done
        break;
    } // Clear console input, output and input history
    DoClearInput();
    ClearInputHistory();
    DoFlush();
    // Log progress
    cLog->LogInfoSafe("Console deinitialised.");
  }
  /* -- Constructor --------------------------------------------- */ protected:
  explicit Console(const ConCmdStaticList &ccslDef) :
    /* -- Initialisers ----------------------------------------------------- */
    GCHelper{ this, &cConsole },       // Initialise global pointer
    InitHelper{ __FUNCTION__ },        // Init helper function name
    Flags{ CF_NONE },                  // No initial flags
    EvtMainRegAuto{ cEvtMain, {        // Default events
      { EMC_CON_UPDATE, bind(&Console::OnForceRedraw, this, _1) },
    } },
    clriPosition{ rbegin() },          // Input position at beginning
    slriInputPosition{                 // Init log position...
      slHistory.crend() },             // ...at beginning
    stInputMaximum(0),                 // No maximum input characters
    stOutputMaximum(0),                // No maximum output lines
    stMaxInputLine(0),                 // No maximum characters per line
    stMaxOutputLine(0),                // No maximum output line
    stMaxOutputLineE(0),               // No maximum output line with ellipsis
    sstPageLines(0),                   // No page up/down lines setting
    sstPageLinesNeg(0),                // No neg page up/down lines setting
    rfDefault{ RD_NONE },              // Default redraw initially set by Init
    rfFlags{ RD_NONE },                // Redraw type
    ccTextColour(COLOUR_WHITE),        // Default white text colour
    acFlags{ AC_NONE },                // No autocomplete flags
    acisciCurrent{ acisList.cend() },  // Autocomplete not initialised
    ccslInt{ ccslDef }                 // Set default commands list
    /* -- No code ---------------------------------------------------------- */
    {}
  /* -- Set page move count ---------------------------------------- */ public:
  CVarReturn SetPageMoveCount(const ssize_t sstAmount)
  { // Deny if invalid value
    if(!CVarToBoolReturn(CVarSimpleSetIntNLG(sstPageLines, sstAmount, 1, 100)))
      return DENY;
    // Set negative too
    sstPageLinesNeg = -sstPageLines;
    // Success
    return ACCEPT;
  }
  /* -- Set time format ---------------------------------------------------- */
  CVarReturn SetTimeFormat(const StdString &strFmt, const StdString &strV)
  { // Verify the new time format and log it
    cLog->LogInfoExSafe("Console time from format '$' is '$'.",
      strFmt, cmSys.ClockFormatTime(strFmt.data()));
    // Accept the new time format
    ssvTimeFormat = strV;
    // Done
    return ACCEPT;
  }
  /* -- Set maximum console line length ------------------------------------ */
  CVarReturn SetMaxInputChars(const size_t stChars)
  { // Deny if out of range
    if(stChars < 256 ||
       stChars > UtilMinimum(UtilMinimum(strConsoleBegin.max_size(),
         strConsoleEnd.max_size()), static_cast<size_t>(16384)))
      return DENY;
    // Reserve buffer sizes for console input
    strConsoleBegin.reserve(stChars);
    strConsoleEnd.reserve(stChars);
    // Set new maximum length
    stMaxInputLine = stChars;
    // Redraw the buffer, it changed
    SetRedraw();
    // Value allowed
    return ACCEPT;
  }
  /* -- Set maximum console line length ------------------------------------ */
  CVarReturn SetMaxOutputChars(const size_t stChars)
  { // Check, set the new value and return if not acceptable
    if(!CVarToBoolReturn(CVarSimpleSetIntNLG(stMaxOutputLine, stChars,
      1024UL, 65536UL)))
        return DENY;
    // Set subtracted value from ellipsis size
    stMaxOutputLineE = stMaxOutputLine - cCommon->CommonEllipsis().size();
    // Value accepted
    return ACCEPT;
  }
  /* -- Set console buffers ------------------------------------------------ */
  CVarReturn SetConsoleOutputLines(const size_t stLines)
  { // Ignore if same value or invalid value or vector can't accept value
    if(stLines < 1 || stLines > 1000000 || stLines > max_size()) return DENY;
    // New value under previous amount? Remove excess lines
    if(stLines < size())
      clriPosition = ConLinesConstRevIt{ erase(cbegin(), StdNext(cbegin(),
        static_cast<ssize_t>(size() - stLines))) };
    // Set new position
    stOutputMaximum = stLines;
    // Completed successfully
    return ACCEPT;
  }
  /* -- Set console buffers ------------------------------------------------ */
  CVarReturn SetConsoleInputLines(const size_t stLines)
  { // OK if same value
    if(GetInputMaximum() == stLines) return ACCEPT;
    // Ignore if same value or invalid value or vector can't accept value
    if(stLines < 1 || stLines > 1000000 || stLines > slHistory.max_size())
      return DENY;
    // New value under previous amount? Erase the rest
    if(stLines < slHistory.size())
      slriInputPosition =
        StrListConstRevIt{ slHistory.erase(slHistory.cbegin(),
          StdNext(slHistory.cbegin(),
            static_cast<ssize_t>(slHistory.size() - stLines))) };
    // Set the new amount
    stInputMaximum = stLines;
    // Completed
    return ACCEPT;
  }
  /* -- Set console auto complete flags ------------------------------------ */
  CVarReturn SetAutoComplete(const AutoCompleteFlagsType acftFlags)
  { // Deny if flags are too much
    if(acftFlags != AC_NONE && (acftFlags & ~AC_MASK)) return DENY;
    // Set new flags
    acFlags.FlagReset(acftFlags);
    // Success
    return ACCEPT;
  }
  /* -- Set console auto copy cvar state ----------------------------------- */
  CVarReturn SetAutoCopyCVar(const bool bState)
    { FlagSetOrClear(CF_AUTOCOPYCVAR, bState); return ACCEPT; }
  /* -- Set console autoscroll state --------------------------------------- */
  CVarReturn SetAutoScroll(const bool bState)
    { FlagSetOrClear(CF_AUTOSCROLL, bState); return ACCEPT; }
  /* -- Set console input refresh rate ------------------------------------- */
  CVarReturn InputRefreshModified(const unsigned uMicroseconds)
    { if(uMicroseconds < 1000 || uMicroseconds > 1000000) return DENY;
      ivInputRefresh.CISetLimit(microseconds{ uMicroseconds });
      return ACCEPT; }
  /* -- Set text-mode console refresh rate --------------------------------- */
  CVarReturn OutputRefreshModified(const unsigned uMilliseconds)
    { if(uMilliseconds < 100 || uMilliseconds > 1000) return DENY;
      ivOutputRefresh.CISetLimit(milliseconds{ uMilliseconds });
      return ACCEPT; }
  /* -- Set console text colour -------------------------------------------- */
  CVarReturn TextForegroundColourModified(const unsigned uNewColour)
    { return CVarSimpleSetIntNG(ccTextColour,
        static_cast<ConColour>(uNewColour), COLOUR_MAX); }
};/* ----------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
