/* == WINCON.HPP =========================================================== **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This is a Windows specific module that handles text only mode       ## **
** ## output which is needed by the engines bot-mode.                     ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace ISysCon {                    // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace IConDef::P;            using namespace ICoord::P;
using namespace IDim::P;               using namespace IDimCoord::P;
using namespace IError::P;             using namespace IEvtMain::P;
using namespace IFormat::P;            using namespace ILog::P;
using namespace IStd::P;               using namespace IStdLib::P;
using namespace IString::P;            using namespace ISysBase::P;
using namespace ISysUtil::P;           using namespace IUtfCodepoint::P;
using namespace IUtfDecoder::P;        using namespace IUtil::P;
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
// -- Palette entry to WIN32 colour lookup --------------------------------- */
using ColourList = StdArray<const WORD, COLOUR_MAX>;
static const ColourList wNDXtoW32C{
  0,                             FOREGROUND_BLUE,
  FOREGROUND_GREEN,              FOREGROUND_GREEN | FOREGROUND_BLUE,
  FOREGROUND_RED,                FOREGROUND_RED | FOREGROUND_BLUE,
  FOREGROUND_RED | FOREGROUND_GREEN,
  FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE,
  FOREGROUND_INTENSITY,          FOREGROUND_INTENSITY | FOREGROUND_BLUE,
  FOREGROUND_INTENSITY | FOREGROUND_GREEN,
  FOREGROUND_INTENSITY | FOREGROUND_GREEN | FOREGROUND_BLUE,
  FOREGROUND_INTENSITY | FOREGROUND_RED,
  FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_BLUE,
  FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN,
  FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE,
};
// -- Palette entry to WIN32 colour lookup --------------------------------- */
static const ColourList wNDXtoW32BC{
  0,                             BACKGROUND_BLUE,
  BACKGROUND_GREEN,              BACKGROUND_GREEN | BACKGROUND_BLUE,
  BACKGROUND_RED,                BACKGROUND_RED | BACKGROUND_BLUE,
  BACKGROUND_RED | BACKGROUND_GREEN,
  BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE,
  BACKGROUND_INTENSITY,          BACKGROUND_INTENSITY | BACKGROUND_BLUE,
  BACKGROUND_INTENSITY | BACKGROUND_GREEN,
  BACKGROUND_INTENSITY | BACKGROUND_GREEN | BACKGROUND_BLUE,
  BACKGROUND_INTENSITY | BACKGROUND_RED,
  BACKGROUND_INTENSITY | BACKGROUND_RED | BACKGROUND_BLUE,
  BACKGROUND_INTENSITY | BACKGROUND_RED | BACKGROUND_GREEN,
  BACKGROUND_INTENSITY | BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE,
};
/* -- Windows Console Class ------------------------------------------------ */
class SysCon :                         // Members initially private
  /* -- Base classes ------------------------------------------------------- */
  public DimCoSizeT,                   // Termina dimensions and cursor coords
  public SysBase,                      // Defined in 'winbase.hpp'
  public SysConBase,                   // Defined in 'syscore.hpp'
  private MutexLock                    // Exit mutex
{ /* -- Private typedefs --------------------------------------------------- */
  using CharInfoVec = StdVector<CHAR_INFO>;
  /* -- Private variables -------------------------------------------------- */
  const StdString &strWine;            // Wine version
  /* -- Console data ----------------------------------------------- */ public:
  HANDLE           hIn, hOut;          // Handle to stdin and stdout
  WORD             wColour,            // Current colour
                   wColourSaved;       // Saved colour
  CharInfoVec      civBuf;             // Display buffers
  /* -- Co-ordinates and limits -------------------------------------------- */
  DWORD            dwCurSize;          // Current Win32Cursor size
  Coord<SHORT>     sCur;               // Current Win32 cursor position
  size_t           stEndPos;           // End position
  DimSizeT         dsSizeM1, dsSizeM2; // Console dimensions minus 1 and 2
  CoordSizeT       csTL, csBR;         // Top-left/lower-right redraw bounds
  /* -- Reset drawing bounds ----------------------------------------------- */
  void ResetDrawingBounds() { csTL.CoordSet(StdMaxSizeT); csBR.CoordSet(0); }
  /* -- Control and break handler (static+thiscall) ------------------------ */
  static BOOL WINAPI CtrlHandlerStatic(DWORD);
  BOOL WINAPI CtrlHandler(DWORD dwCtrlType)
  { // Get event information
    StdStringView ssvEvent;
    switch(dwCtrlType)
    { // Note that we store a character in the first column of the string to
      // say if this event has a timer set by Windows that will forcefully
      // terminate the app when expired. '.' means no, '!' is yes.
      case CTRL_C_EVENT        : if(!bBreakEnabled) return TRUE;
                                 ssvEvent = ".ctrl+c";     break;
      case CTRL_CLOSE_EVENT    : ssvEvent = "!close";      break;
      case CTRL_BREAK_EVENT    : if(!bBreakEnabled) return TRUE;
                                 ssvEvent = ".ctrl+break"; break;
      case CTRL_LOGOFF_EVENT   : ssvEvent = "!logoff";     break;
      case CTRL_SHUTDOWN_EVENT : ssvEvent = "!shutdown";   break;
      default                  : ssvEvent = ".unknown";    break;
    } // Log event
    cLog->LogWarningExSafe(
      "SysCon got operating system event $<$>, shutting down...",
      ssvEvent.substr(1), dwCtrlType);
    // Because windows will terminate my process after this function returns
    // We'll need to wait for the exit
    if(ssvEvent.front() == '!')
    { // Lock mutex
      MutexUniqueCall([this](UniqueLock &ulLock){
        // Ignore if we've already exited which can happen if shutdown and
        // break events occur at the same time.
        if(FlagIsSet(SCO_EXIT)) return;
        // Set exit flag so when main loop informs us that it cleaned up
        // properly, it can exit immediately cleaning everything up.
        FlagSet(SCO_EXIT);
        // Show warning
        cLog->LogWarningSafe("WARNING: Windows wants this application to "
          "shut down NOW! Consider using the 'quit' command or 'ctrl+c' "
          "instead of using the X window button or shutting down/logging off. "
          "There could be data loss as Windows may force terminate this "
          "application after five seconds of this message. Trying to save as "
          "much as possible to disk...");
        // Send logout event
        cEvtMain->EvtMainRequestQuit();
        // Wait for main thread to clean up so we can exit
        cvExit.wait(ulLock);
      });
    } // Send normal exit event
    else cEvtMain->EvtMainRequestQuit();
    // Block default event
    return TRUE;
  }
  /* -- Check keys --------------------------------------------------------- */
  KeyType GetKey(int &iKey, int &iMods)
  { // Return's key data
    INPUT_RECORD iData;
    // Number of items read
    DWORD dwRead;
    // See if key is there before potentially blocking execution. If failed?
    if(!PeekConsoleInput(hIn, &iData, 1, &dwRead))
    { // Report warning in log and return nothing read
      cLog->LogWarningExSafe("SysCon failed to peek console input: $!",
        SysError());
      return KT_NONE;
    } // Return if nothing read
    if(!dwRead) return KT_NONE;
    // Read key that is waiting for us. If failed?
    if(!ReadConsoleInput(hIn, &iData, 1, &dwRead))
    { // Report warning in log and return nothing read
      cLog->LogWarningExSafe("SysCon failed to read console input: $!",
        SysError());
      return KT_NONE;
    } // Return if nothing read
    if(!dwRead) return KT_NONE;
    // Clear key commands
    iKey = GLFW_KEY_UNKNOWN;
    iMods = 0;
    // Is a keypress by default
    KeyType ktType = KT_KEY;
    // If we have a key event and a key is down?
    if(iData.EventType & KEY_EVENT)
    { // Key is down?
      if(iData.Event.KeyEvent.bKeyDown)
      { // What virtual key was pressed?
        switch(iData.Event.KeyEvent.wVirtualKeyCode)
        { // Valid key
          case VK_PRIOR  : iKey = GLFW_KEY_PAGE_UP;   break;
          case VK_NEXT   : iKey = GLFW_KEY_PAGE_DOWN; break;
          case VK_HOME   : iKey = GLFW_KEY_HOME;      break;
          case VK_END    : iKey = GLFW_KEY_END;       break;
          case VK_BACK   : iKey = GLFW_KEY_BACKSPACE; break;
          case VK_INSERT : iKey = GLFW_KEY_INSERT;    break;
          case VK_DELETE : iKey = GLFW_KEY_DELETE;    break;
          case VK_UP     : iKey = GLFW_KEY_UP;        break;
          case VK_DOWN   : iKey = GLFW_KEY_DOWN;      break;
          case VK_ESCAPE : iKey = GLFW_KEY_ESCAPE;    break;
          case VK_LEFT   : iKey = GLFW_KEY_LEFT;      break;
          case VK_RIGHT  : iKey = GLFW_KEY_RIGHT;     break;
          case VK_RETURN : iKey = GLFW_KEY_ENTER;     break;
          case VK_TAB    : iKey = GLFW_KEY_TAB;       break;
          // Key not supported?
          default: if(iData.Event.KeyEvent.uChar.UnicodeChar)
          { // Set the character code and return character type
            iKey = iData.Event.KeyEvent.uChar.UnicodeChar;
            ktType = KT_CHAR;
          } // Done
          break;
        }
      } // Key was pasted by Windows using right click or paste menu?
      else if(iData.Event.KeyEvent.wVirtualKeyCode == VK_MENU)
      { // Set key and flag if valid
        if(iData.Event.KeyEvent.uChar.UnicodeChar)
        {// Set the character code and return character type
          iKey = iData.Event.KeyEvent.uChar.UnicodeChar;
          ktType = KT_CHAR;
        }
      } // Reference to control keys state
      const DWORD &dwCFlag = iData.Event.KeyEvent.dwControlKeyState;
      // Add control modifier if pressed
      if(dwCFlag & LEFT_CTRL_PRESSED || dwCFlag & RIGHT_CTRL_PRESSED)
        iMods |= GLFW_MOD_CONTROL;
      // Add alt modifier if pressed
      if(dwCFlag & LEFT_ALT_PRESSED || dwCFlag & RIGHT_ALT_PRESSED)
        iMods |= GLFW_MOD_ALT;
      // Add shift modifier if pressed
      if(dwCFlag & SHIFT_PRESSED) iMods |= GLFW_MOD_SHIFT;
    } // Mouse event and it's a mouse wheel operation?
    if(iData.EventType & MOUSE_EVENT &&
      iData.Event.MouseEvent.dwEventFlags & MOUSE_WHEELED)
    { // Get scroll amount
      const int iAmount =
        UtilHighWord<int>(iData.Event.MouseEvent.dwButtonState);
      // If wheel went backgrounds. Scroll downwards else upwards
      if(iAmount < 0) iKey = GLFW_KEY_PAGE_DOWN;
      else if(iAmount > 0) iKey = GLFW_KEY_PAGE_UP;
    } // The window was resized? Make sure we resize
    if(iData.EventType & WINDOW_BUFFER_SIZE_EVENT)
      UpdateSize(
        static_cast<size_t>(iData.Event.WindowBufferSizeEvent.dwSize.X),
        static_cast<size_t>(iData.Event.WindowBufferSizeEvent.dwSize.Y));
    // We read an event
    return ktType;
  }
  /* -- Return current absolute position ----------------------------------- */
  size_t GetPos() const { return (CoordGetY() * DimGetWidth()) + CoordGetX(); }
  /* -- Return right most absolute line position --------------------------- */
  size_t GetPosEOL() const
    { return (CoordGetY() * DimGetWidth()) + DimGetWidth(); }
  /* -- Return end position ------------------------------------------------ */
  size_t EndPos() const { return stEndPos; }
  /* -- Return absolute screen buffer end position with bounds check ------- */
  size_t SafeEnd(const size_t stPos) const
    { return UtilMinimum(stPos, EndPos()); }
  /* -- Set new writing colour --------------------------------------------- */
  void SetColour(const WORD wNColour) { wColour = wNColour; }
  /* -- Set cursor size ---------------------------------------------------- */
  void SetCursorMode(const bool bInsert)
  { // Return if we already have this cursor siz
    const DWORD dwSize = bInsert ? 10 : 100;
    if(dwSize == dwCurSize) return;
    // Set new size and update size on success? Update cached value
    const CONSOLE_CURSOR_INFO
      cciInfo{ dwSize, FlagIsSetTwo(SCO_CURVISIBLE, TRUE, FALSE) };
    if(SetConsoleCursorInfo(hOut, &cciInfo))
      { dwCurSize = dwSize; return; }
    // Failed so show error in log
    cLog->LogErrorExSafe("SysCon failed to set cursor size from $ to $: $!",
      dwCurSize, dwSize, SysError());
  }
  /* -- Set cursor visibility ---------------------------------------------- */
  void SetCursorVisibility(const bool bVisible)
  { // Return if cursor visibility already set
    if(bVisible == FlagIsSet(SCO_CURVISIBLE)) return;
    // Set new size and update size if succeeded?
    const CONSOLE_CURSOR_INFO
      cciInfo{ dwCurSize, bVisible ? TRUE : FALSE };
    if(SetConsoleCursorInfo(hOut, &cciInfo))
      return FlagSetOrClear(SCO_CURVISIBLE, bVisible);
    // Show error in log for failure
    cLog->LogErrorExSafe(
      "SysCon failed to set cursor visibility from $ to $: $!",
      StrFromBoolTF(FlagIsSet(SCO_CURVISIBLE)), StrFromBoolTF(bVisible),
      SysError());
  }
  /* -- Set cursor position ------------------------------------------------ */
  void SetCursor(const COORD &cData)
  { // Return if cursor position the same
    if(cData.X == sCur.CoordGetX() && cData.Y == sCur.CoordGetY()) return;
    // Set new cursor co-ordinates and return if valid position
    if(SetConsoleCursorPosition(hOut, cData))
      return sCur.CoordSet(cData.X, cData.Y);
    // Show error in log for failure
    cLog->LogErrorExSafe(
      "SysCon failed to set cursor position from $x$ to $x$: $!",
      sCur.CoordGetX(), sCur.CoordGetY(), cData.X, cData.Y, SysError());
  }
  /* -- Commit buffer ------------------------------------------------------ */
  void CommitBuffer()
  { // Done if no bounds changed
    if(csTL.CoordGetX() == StdMaxSizeT || csTL.CoordGetY() == StdMaxSizeT)
      return;
    // Set drawing region
    SMALL_RECT srBounds{ csTL.CoordGetX<SHORT>(), csTL.CoordGetY<SHORT>(),
                         csBR.CoordGetX<SHORT>(), csBR.CoordGetY<SHORT>() };
    // Do the clear and if we wrote bytes?
    if(WriteConsoleOutputW(hOut, civBuf.data(),
       { DimGetWidth<SHORT>(), DimGetHeight<SHORT>() },
       { csTL.CoordGetX<SHORT>(), csTL.CoordGetY<SHORT>() }, &srBounds))
      ResetDrawingBounds();
    // Else show error in log and leave drawing bounds as is
    else cLog->LogWarningExSafe("SysCon failed to write console output: $!",
      SysError());
  }
  /* -- Set a character at the specified screen buffer position ------------ */
  void SetCharPos(const size_t stPos, const UtfCodepoint utcChar = ' ')
  { // Get pointer to character ata
    CHAR_INFO &ciCell = civBuf[stPos];
    // Convert parameters to native format
    WCHAR wcChar = static_cast<WCHAR>(utcChar);
    // Character is the same?
    if(wcChar == ciCell.Char.UnicodeChar)
    { // Return if colour is the same
      if(wColour == ciCell.Attributes) return;
      // Set new colour code
      ciCell.Attributes = wColour;
    } // Character is not the same
    else
    { // Set new character code
      ciCell.Char.UnicodeChar = wcChar;
      // Set new colour code
      if(wColour != ciCell.Attributes) ciCell.Attributes = wColour;
    } // Update drawing bounds if neccesary
    const size_t stCX = stPos % DimGetWidth();
    if(stCX < csTL.CoordGetX()) csTL.CoordSetX(stCX);
    if(stCX > csBR.CoordGetX()) csBR.CoordSetX(stCX);
    const size_t stCY = stPos / DimGetWidth();
    if(stCY < csTL.CoordGetY()) csTL.CoordSetY(stCY);
    if(stCY > csBR.CoordGetY()) csBR.CoordSetY(stCY);
  }
  /* -- Set a character at the current position ---------------------------- */
  void SetChar(const UtfCodepoint utcChar = ' ')
    { SetCharPos(GetPos(), utcChar); }
  /* -- Clear to end of line ----------------------------------------------- */
  void ClearLine()
  { // Get number of chars to write
    const size_t stEnd = SafeEnd(GetPosEOL());
    // For each character index in the buffer
    for(size_t stPos = GetPos(); stPos < stEnd; ++stPos) SetCharPos(stPos);
  }
  /* -- Save and restore colour -------------------------------------------- */
  void PushColour() { wColourSaved = wColour; }
  void PopColour() { wColour = wColourSaved; }
  /* -- Distance ----------------------------------------------------------- */
  unsigned Distance(const unsigned uD1, const unsigned uD2)
  { // Calculate deltas of components
    const unsigned
      uDeltaR = ((uD1 & 0x00FF0000) >> 16) - ((uD2 & 0x00FF0000) >> 16),
      uDeltaG = ((uD1 & 0x0000FF00) >>  8) - ((uD2 & 0x0000FF00) >>  8),
      uDeltaB =  (uD1 & 0x000000FF)        -  (uD2 & 0x000000FF);
    // Return distance
    return uDeltaR * uDeltaR + uDeltaG * uDeltaG + uDeltaB * uDeltaB;
  }
  /* -- Set colour as integer helper function ------------------------------ */
  void SetColourInteger(const unsigned uColour, const WORD wClearFlags,
    const ColourList &wLookup)
  { // Minimum distance between colour and closest colour
    unsigned uMinDist = Distance(uColour, ConColourToRGB(COLOUR_BLACK));
    // Prepare first colour
    size_t stChosen = 0;
    // Walk through available colours
    for(size_t stIndex = 1; stIndex < COLOUR_MAX; ++stIndex)
    { // Get current distance between specified colour and colour in pallette
      unsigned uCurDist =
        Distance(uColour, ConColourToRGB(static_cast<ConColour>(stIndex)));
      // Ignore the entry if is not near the minimum
      if(uCurDist >= uMinDist) continue;
      // Update new selected colour and chosen index
      uMinDist = uCurDist;
      stChosen = stIndex;
    } // Set chosen colour
    wColour = (wColour & ~wClearFlags) | wLookup[stChosen];
  }
  /* -- Set foreground colour as int --------------------------------------- */
  void SetForegroundInteger(const unsigned uColour)
    { SetColourInteger(uColour, FOREGROUND_RED | FOREGROUND_GREEN |
        FOREGROUND_BLUE | FOREGROUND_INTENSITY, wNDXtoW32C); }
  /* -- Set background colour as int --------------------------------------- */
  void SetBackgroundInteger(const unsigned uColour)
    { SetColourInteger(uColour, BACKGROUND_RED | BACKGROUND_GREEN |
        BACKGROUND_BLUE | BACKGROUND_INTENSITY, wNDXtoW32BC); }
  /* -- Handle print control character ------------------------------------- */
  void HandlePrintControl(UtfDecoder &udStr, const bool bSimulation)
  { // Handle the control character
    FormatPrintControl(udStr, bSimulation,
      [this](const unsigned uCol) { SetForegroundInteger(uCol); },
      [this]() { PushColour(); },
      [this]() { PopColour(); },
      [this](const unsigned uCol) { SetBackgroundInteger(uCol); },
      []() { /* No push background yet */ },
      []() { /* No pop background yet */ },
      [](const unsigned){});
  }
  /* -- Locate a supported character while checking if word can be printed - */
  bool PrintGetWord(UtfDecoder &udStr, size_t stXp, const size_t stWi)
  { // Save position because we're not drawing anything
    StringViewConstIt svciPtr{ udStr.UtfGetPos() };
    // Until null character. Which control token?
    NextCharacter: switch(udStr.UtfNext())
    { // End of string, return or space char? Restore pos and return no wrap
      case '\0': case '\n': case ' ': udStr.UtfSetPos(svciPtr); return false;
      // Other control character? Handle print control characters
      case '\r': HandlePrintControl(udStr, true); break;
      // Normal character
      default:
        // Printing next character would exceed wrap width?
        if(1 + stXp >= stWi)
        { // Restore position and wrap to next position
          udStr.UtfSetPos(svciPtr);
          return true;
        } // Move X along
        ++stXp;
        // Done
        break;
    } // Enumerate to next character again if we can
    goto NextCharacter;
  }
  /* -- Handle return on print --------------------------------------------- */
  void HandleReturnSimulated(UtfDecoder &udStr, size_t &stXp, size_t &stYp,
    const size_t stIn)
  { // Go down own line and set indentation
    stXp = stIn;
    ++stYp;
    // Discard further spaces and return string minus one space
    udStr.UtfIgnore(' ');
  }
  /* -- If co-ordinates are in valid range to draw ------------------------- */
  bool ValidY(const size_t stYp)
    { return stYp >= 1 && stYp <= dsSizeM1.DimGetHeight(); }
  /* -- Handle return on print --------------------------------------------- */
  void HandleReturn(UtfDecoder &udStr, const size_t stIn)
  { // If we can draw on this Y? Clear up till the end
    if(ValidY(CoordGetY())) ClearLine();
    // If we can draw on the next line too? Clear up to indentation
    CoordIncY();
    if(ValidY(CoordGetY()))
      for(CoordSetX(0); CoordGetX() < stIn; CoordIncX())
        SetChar();
    // We cann't draw on the next line? Just set new indentation position
    else CoordSetX(stIn);
    // Discard further spaces and return string minus one space
    udStr.UtfIgnore(' ');
  }
  /* -- Clean-up drawing flags and colour ---------------------------------- */
  void CleanupProcessing()
    { FormatHandleFinish([this](){ PopColour(); }, [](){}); }
  /* -- Write data upwards and wrapping (same as what Char::* does) -------- */
  size_t WriteLineWU(UtfDecoder &udStr)
  { // Indent
    const size_t stIndent = 1;
    // Simulated cursor position
    size_t stXp = 0, stYp = 1;
    // Until null character, which character?
    NextCharacter1: switch(udStr.UtfNext())
    { // End of string? Goto next stage
      case '\0': goto Done1;
      // Carriage return?
      case '\n': HandleReturnSimulated(udStr, stXp, stYp, stIndent); break;
      // Other control character? Handle print control characters
      case '\r': HandlePrintControl(udStr, true); break;
      // Whitespace character?
      case ' ':
        // Move X position forward
        ++stXp;
        // Ignore if the space character processed went over the limit OR
        // Check if the draw length of the next word would go off the limit
        // and if either did? Handle the return!
        if(1 + stXp > DimGetWidth() ||
           PrintGetWord(udStr, stXp, DimGetWidth()))
          HandleReturnSimulated(udStr, stXp, stYp, stIndent);
        // Done
        break;
      // Normal character
      default:
        // Printing next character would exceed wrap width? Wrap and indent
        if(1 + stXp > DimGetWidth())
          HandleReturnSimulated(udStr, stXp, stYp, stIndent);
        // No exceed, move X position forward
        stXp += 1;
        // Done
        break;
    } // Enumerate to next character again if we can
    goto NextCharacter1;
    // Restore previous colour incase it was changed
    Done1: CleanupProcessing();
    // Reset the iterator on the UTF string.
    udStr.UtfReset();
    // Set actual cursor position
    CoordSetX(0);
    CoordDecY(stYp);
    // Record original X and Y position
    const size_t stXO = CoordGetX() + stIndent;
    // Until null character, which character?
    NextCharacter2: switch(const UtfCodepoint utcChar = udStr.UtfNext())
    { // End of string?
      case '\0':
        // Clear the rest of the line
        if(ValidY(CoordGetY())) ClearLine();
        // Restore colour
        CleanupProcessing();
        // Return height of printed text
        return stYp;
      // Carriage return?
      case '\n': HandleReturn(udStr, stXO); break;
      // Other control character? Handle print control characters
      case '\r': HandlePrintControl(udStr, false); break;
      // Whitespace character?
      case ' ':
        // Do the print if we can
        if(ValidY(CoordGetY())) SetChar(utcChar);
        // Move the next X position
        CoordIncX();
        // Ignore if the space character processed went over the limit OR
        // Check if the draw length of the next word would go off the limit
        // and if either did? Handle the wrapping
        if(1 + CoordGetX() > DimGetWidth() ||
           PrintGetWord(udStr, CoordGetX(), DimGetWidth()))
          HandleReturn(udStr, stXO);
        // Done
        break;
        // Normal character
      default:
        // Printing next character would exceed wrap width?
        if(CoordGetX() + 1 > DimGetWidth())
        { // Handle the wrapping
          HandleReturn(udStr, stXO);
          // If we can print the character? Print the character
          if(ValidY(CoordGetY())) SetChar(utcChar);
        } // Wouldn't wrap so if we can print the character? Print the char
        else if(ValidY(CoordGetY())) SetChar(utcChar);
        // Move along the X position
        CoordIncX();
        // Done
        break;
    } // Enumerate to next character again if we can
    goto NextCharacter2;
  }
  /* -- Write data --------------------------------------------------------- */
  void WriteLine(UtfDecoder &udStr, const size_t stMax, const bool bClrEOL)
  { // Get current absolute character position in screen buffer
    size_t stPos = GetPos();
    // Get end of line position
    const size_t stPosEOL = SafeEnd(GetPosEOL());
    // Get absolute end position in screen buffer to protect from overrun
    const size_t stEnd = UtilMinimum(stPosEOL, SafeEnd(stPos + stMax));
    // For each character index in the buffer
    while(const UtfCodepoint utcChar = udStr.UtfNext())
    { // Compare character
      switch(utcChar)
      { // Carriage return? (impossible).
        case '\n': break;
        // Is a control character?
        case '\r': HandlePrintControl(udStr, false); break;
        // Get pointer to character ata
        default : SetCharPos(stPos++, utcChar); break;
      } // Increase position in screen buffer and break if at end of string/buf
      if(stPos >= stEnd) break;
    } // Now we need to clear old characters up to the end of line
    if(bClrEOL) while(stPos < stPosEOL) SetCharPos(stPos++);
  }
  /* -- Redraw status input text ------------------------------------------- */
  void RedrawInputBar(const StdString &strIL, const StdString &strIR)
  { // Set cursor position
    CoordSet(0, dsSizeM1.DimGetHeight());
    // Set input bar colour
    SetColour(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE |
      BACKGROUND_INTENSITY | FOREGROUND_INTENSITY | BACKGROUND_RED);
    // Clear the line with the above colour
    ClearLine();
    // Length of left part of text
    CoordSetX(1);
    // Left string length
    size_t stLen;
    // Have left side text?
    if(!strIL.empty())
    { // Put left text in a UTF container
      UtfDecoder udStr{ strIL };
      // Set length
      stLen = udStr.UtfLength();
      // Reset at scrolled position
      udStr.UtfReset(strIL.data());
      // Skip characters to the point we're scrolled at. Forcing the first
      // argument to 'int' to make sure a negative value is clamped properly.
      udStr.UtfSkip(static_cast<size_t>
        (UtilMaximum(static_cast<ssize_t>(stLen - dsSizeM2.DimGetWidth()),
                     static_cast<ssize_t>(0))));
      // Draw start of input text
      WriteLine(udStr, dsSizeM2.DimGetWidth(), false);
    } // Left size of text is zero long
    else stLen = 0;
    // Calculate length plus one
    const size_t stLenP1 = 1 + stLen;
    // Have right side of text and have characters left on screen to spare?
    if(!strIR.empty() && stLen < dsSizeM2.DimGetWidth())
    { // Set cursor position
      CoordSet(stLenP1, dsSizeM1.DimGetHeight());
      // Reset again and write the string
      UtfDecoder udInput{ strIR };
      WriteLine(udInput, dsSizeM2.DimGetWidth() - stLen, false);
    } // Set cursor position
    SetCursor({
      UtilMinimum(dsSizeM1.DimGetWidth<SHORT>(), static_cast<SHORT>(stLenP1)),
      dsSizeM1.DimGetHeight<SHORT>() });
    // Set cursor visiiblity
    SetCursorVisibility(true);
  }
  /* -- Set a space at the specified X position ---------------------------- */
  void SetWhitespace(const size_t stPos = 0)
  { // Set start position
    CoordSetX(stPos);
    // Set the whitespace
    SetChar();
    // Move on
    CoordIncX();
  }
  /* -- Redraw a status bar ------------------------------------------------ */
  void RedrawStatus(const size_t stSY, const StdString &strL,
    const StdString &strR)
  { // Reset drawing row
    CoordSetY(stSY);
    // Set colour
    SetColour(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE |
      FOREGROUND_INTENSITY | BACKGROUND_BLUE);
    // Get length of left and right part of string
    UtfDecoder udLeft{ strL }, udRight{ strR };
    const size_t stL = udLeft.UtfLength(),
                 stLC = UtilMinimum(stL, dsSizeM2.DimGetWidth()),
                 stR = udRight.UtfLength(),
                 stRC = UtilMinimum(stR, dsSizeM2.DimGetWidth());
    // If we have left status text length?
    if(stLC)
    { // If the right text would not completely obscure the left text?
      if(stRC < dsSizeM2.DimGetWidth())
      { // Set start position, clear the character and move forward
        SetWhitespace();
        // Reset left text position
        udLeft.UtfReset();
        // Put string in a container and draw the string with left align
        WriteLine(udLeft, stLC, false);
        // Update X position
        CoordIncX(stLC);
        // If there is no right text we can just clear to the end of line
        if(!stRC) return ClearLine();
      } // No length of left text? Set initial position.
      else CoordSetX(1);
    } // If there is no right next
    else if(!stRC)
    { // Select start of line
      CoordSetX(0);
      // Clear to end of line
      return ClearLine();
    } // No length of left text and have right text? Set starting whitespace.
    else SetWhitespace();
    // Both texts can only share 'stWm2' characters so they need to share
    // this limited space. If there is enough space for both?
    const size_t stTotal = UtilMinimum(dsSizeM2.DimGetWidth(), stLC + stRC);
    if(stTotal < dsSizeM2.DimGetWidth())
    { // Get position to write at
      size_t stPos = GetPos();
      const size_t stSpaces = dsSizeM2.DimGetWidth() - stTotal,
                   stEnd = SafeEnd(stPos + stSpaces);
      // Repeat writing spaces until we've reached the end position
      do SetCharPos(stPos); while(++stPos < stEnd);
      // Move X along the number of spaces we wrote
      CoordIncX(stSpaces);
    } // We didn't need to draw any spaces? Set final whitespace.
    else SetWhitespace(dsSizeM2.DimGetWidth() - stRC);
    // Reset right string position
    udRight.UtfReset();
    // Write the line and clear the rest
    WriteLine(udRight, stRC, true);
  }
  /* -- Redraw bottom status bar ------------------------------------------- */
  void RedrawStatusBar(const StdString &strSL, const StdString &strSR)
    { RedrawStatus(dsSizeM1.DimGetHeight(), strSL, strSR);
      SetCursorVisibility(false); }
  /* -- Redraw title status bar -------------------------------------------- */
  void RedrawTitleBar(const StdString &strTL, const StdString &strTR)
    { RedrawStatus(0, strTL, strTR); }
  /* -- Redraw console buffer ---------------------------------------------- */
  void RedrawBuffer(const ConLines &clLines,
    const ConLinesConstRevIt &clcriStart)
  { // Reset cursor position to top left of drawing area
    CoordSet(0, dsSizeM1.DimGetHeight());
    // Set default text colour
    SetColour(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    // Draw until we go off the top of the screen
    for(ConLinesConstRevIt clcriIt{ clcriStart };
                           clcriIt != clLines.crend() && ValidY(CoordGetY());
                         ++clcriIt)
    { // Get structure
      const ConLine &clLine = *clcriIt;
      // Convert RGB colour to Win32 console id colour
      SetColour(wNDXtoW32C[clLine.ccColour]);
      // Put text in a UTF container and write the data. Note: Although
      // stY could go effectively negative and we're not using a signed value
      // we can make sure we don't access any OOB memory by just checking that
      // the co-ordinates while drawing, we don't have to worry about the
      // integer wrapping at all we are not drawing.
      UtfDecoder udLine{ clLine.strLine };
      CoordDecY(WriteLineWU(udLine) - 1);
    } // Done if there is no lines to clear up to the top
    if(!ValidY(CoordGetY())) return;
    // Goto beginning so we can clear lines
    CoordSetX(0);
    // Clear extra lines we didn't draw too
    for(CoordDecY(); CoordGetY(); CoordDecY()) ClearLine();
  }
  /* -- Update console window info ----------------------------------------- */
  void UpdateWindowInfo(const SHORT sRight, const SHORT sBottom)
  { // Set the console window information
    const SMALL_RECT rBounds{ 0, 0, sRight, sBottom };
    if(!SetConsoleWindowInfo(hOut, TRUE, &rBounds))
      cLog->LogErrorExSafe(
        "SysCon failed to set window info bounds to $x$x$x$: $!",
        rBounds.Left, rBounds.Top, rBounds.Right, rBounds.Bottom, SysError());
  }
  /* -- Update console screen buffer size ---------------------------------- */
  void UpdateScreenBufferSize(const SHORT sX, const SHORT sY)
  { // Set the console screen buffer size
    const COORD cSize{ static_cast<SHORT>(sX), static_cast<SHORT>(sY) };
    if(!SetConsoleScreenBufferSize(hOut, cSize))
      cLog->LogErrorExSafe(
        "SysCon failed to set screen buffer size to $x$: $!",
        cSize.X, cSize.Y, SysError());
  }
  /* -- Update size -------------------------------------------------------- */
  void UpdateSize(const size_t _stW, const size_t _stH)
  { // Set new bounds minus one and two.
    dsSizeM1.DimSet(_stW - 1, _stH - 1);
    dsSizeM2.DimSet(_stW - 2, _stH - 2);
    // Buffer size is smaller than the current?
    if(_stW < DimGetWidth() || _stH < DimGetHeight())
    { // Update window size before buffer size
      UpdateWindowInfo(dsSizeM1.DimGetWidth<SHORT>(),
        dsSizeM1.DimGetHeight<SHORT>());
      UpdateScreenBufferSize(static_cast<SHORT>(_stW),
        static_cast<SHORT>(_stH));
    } // Buffer size is equal or greater than the current?
    else
    { // Update buffer size before the window size
      UpdateScreenBufferSize(static_cast<SHORT>(_stW),
        static_cast<SHORT>(_stH));
      UpdateWindowInfo(dsSizeM1.DimGetWidth<SHORT>(),
        dsSizeM1.DimGetHeight<SHORT>());
    } // Calculate total number of characters
    const size_t stWtH = _stW * _stH;
    // Resize character buffer used for writing to the buffer
    civBuf.resize(stWtH);
    // Free any excess memory when resized down
    civBuf.shrink_to_fit();
    // Fill the entire cached screen buffer with the default character. This
    // make sure every character is rewritten to when the entire screen buffer
    // has changed.
    const CHAR_INFO ciItem{ { 32 },
      FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_RED };
    StdFill(par_unseq, civBuf.begin(), civBuf.end(), ciItem);
    // Initialise drawing bounds
    ResetDrawingBounds();
    // Set maximum buffer character count
    stEndPos = stWtH + _stW;
    // Update new size and reset default cursor position to zero
    DimSet(_stW, _stH);
    CoordSet();
    // Force a console buffer update
    cEvtMain->EvtCoreAdd(EMC_CON_UPDATE, DimGetWidth(), DimGetHeight());
  }
  /* -- Initialise --------------------------------------------------------- */
  void LoadDefaults()
  { // Get console screen buffer window info
    CONSOLE_SCREEN_BUFFER_INFO csbInfo;
    if(!GetConsoleScreenBufferInfo(hOut, &csbInfo))
      XCS("Failed to get cursor position!");
    // Update system cursor position
    sCur.CoordSet(csbInfo.dwCursorPosition.X, csbInfo.dwCursorPosition.Y);
    wColour = csbInfo.wAttributes;
    // Get console cursor information so we don't have to send api commands
    // when the current cursor info is the same.
    CONSOLE_CURSOR_INFO cciData;
    if(!GetConsoleCursorInfo(hOut, &cciData))
      XCS("Failed to get cursor info!");
    dwCurSize = cciData.dwSize;
    FlagSetOrClear(SCO_CURVISIBLE, cciData.bVisible);
  }
  /* -- Update window size and redraw buffer ------------------------------- */
  void ForceRedrawTerminal()
    { UpdateSize(DimGetWidth(), DimGetHeight()); CommitBuffer(); }
  /* -- DeInitialise ------------------------------------------------------- */
  void SysConDeInit()
  { // Done if console not opened
    if(IsNotWindowHandleSet()) return;
    // System console is deinitialising
    cLog->LogDebugSafe("SysCon deinitialising...");
    // Unset control and break handler
    if(!SetConsoleCtrlHandler(CtrlHandlerStatic, FALSE))
      cLog->LogErrorExSafe(
        "SysCon failed to clear console control handler: $!", SysError());
    // Destroy console window
    if(!FreeConsole())
      cLog->LogErrorExSafe("SysCon failed to close console window: $!",
        SysError());
    // No longer opened
    SetWindowDestroyed();
    // Clear screen buffer
    civBuf.clear();
    // System console is deinitialised
    cLog->LogDebugSafe("SysCon deinitialised.");
  }
  /* -- Initialise --------------------------------------------------------- */
  void SysConInit(const char*const cpTitle, const size_t _stW,
    const size_t _stH, const bool bNoClose)
  { // Console class initialised
    if(IsWindowHandleSet()) XC("System console already allocated!");
    // System console is initialising
    cLog->LogDebugSafe("SysCon initialising...");
    // Create a console window and if failed and the error is it not because
    // 'access denied' or no wine running? Then throw error. Wine cannot
    // AllocConsole() but can still run on the existing terminal screen if we
    // ignore the error.
    if(!AllocConsole() &&
        (SysIsNotErrorCode(ERROR_ACCESS_DENIED) || strWine.empty()))
      XCS("Failed to allocate console window!");
    // Get console window handle and if failed?
    SetWindowHandle(GetConsoleWindow());
    if(IsNotWindowHandleSet())
    { // Close console because it is not handled without hwndConsole
      FreeConsole();
      // Throw the error
      XCS("Failed to retrieve console window handle!");
    } // Set console window title (doesn't matter if failed)
    if(!SetConsoleTitleW(UTFtoS16(cpTitle).data()))
      XCS("Failed to set window title!", "Title", cpTitle);
    // Get output handle
    hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if(hOut == INVALID_HANDLE_VALUE)
      XCS("Failed to get standard output handle!");
    // Get input handle
    hIn = GetStdHandle(STD_INPUT_HANDLE);
    if(hIn == INVALID_HANDLE_VALUE)
      XCS("Failed to get standard input handle!");
    // Load settings from current console window
    LoadDefaults();
    // Update window size
    UpdateSize(_stW, _stH);
    // Set control and break handler
    if(!SetConsoleCtrlHandler(CtrlHandlerStatic, TRUE))
      XCS("Failed to set console control handler!");
    // If we're disabling the close button? Get handle to menu and gray the
    // close button and delete the close menu option. Throw if failed.
    if(bNoClose)
      if(const HMENU hMenu = GetSystemMenu(GetWindowHandle(), FALSE))
        if(!DeleteMenu(hMenu, SC_CLOSE, MF_BYCOMMAND))
          XCS("Failed to delete close menu option!");
    // System console is initialised
    cLog->LogDebugSafe("SysCon initialised.");
  }
  /* -- Destructor ---------------------------------------------- */ protected:
  DTORHELPER(~SysCon, SysConDeInit())
  /* -- Constructor -------------------------------------------------------- */
  explicit SysCon(const StdString &strW): // Wine version if applicable
    /* -- Initialisers ----------------------------------------------------- */
    strWine{ strW },                   // Set reference to wine version
    hIn(nullptr), hOut(nullptr),       // Handles to input and output streams
    wColour(0),                        // Default colour
    wColourSaved(0),                   // Saved colour
    dwCurSize(0),                      // Current cursor size
    stEndPos(0)                        // Ending position
    /* -- Set console output codepage to UTF-8 ----------------------------- */
    { SetConsoleOutputCP(CP_UTF8); }
  /* -- Set maximum console line length ---------------------------- */ public:
  CVarReturn RowsModified(const size_t stRows)
  { // Deny if out of range. The maximum value is a SHORT from Win32 API.
    if(stRows < 25 || UtilIntWillOverflow<SHORT>(stRows)) return DENY;
    // Update the buffer size if console is opened
    if(IsWindowHandleSet()) UpdateSize(DimGetWidth(), stRows);
    // Value allowed
    return ACCEPT;
  }
  /* -- Set maximum console line length ------------------------------------ */
  CVarReturn ColsModified(const size_t stCols)
  { // Deny if out of range. The maximum value is a SHORT from Win32 API.
    if(stCols < 80 || UtilIntWillOverflow<SHORT>(stCols)) return DENY;
    // Update the buffer size
    if(IsWindowHandleSet()) UpdateSize(stCols, DimGetHeight());
    // Value allowed
    return ACCEPT;
  }
};/* ----------------------------------------------------------------------- */
#define ENGINE_SYSCON_CALLBACKS() \
  BOOL WINAPI ISysCon::P::SysCon::CtrlHandlerStatic(DWORD dwCtrlType)\
    { return ISystem::P::cSystem->CtrlHandler(dwCtrlType); }
/* ------------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
