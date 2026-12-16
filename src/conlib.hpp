/* == CONLIB.HPP =========================================================== **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This module is included by 'core.cpp' inside the 'Core' class       ## **
** ## constructor initialisers and thus a part of the 'E::ICore'          ## **
** ## namespace which contains all the default console commands. Make     ## **
** ## sure to update the 'ConCmdEnums' enum scope in 'condef.hpp' if you  ## **
** ## modify the order, remove or add new console commands.               ## **
** ######################################################################### **
** ## This file is also parsed by the engine project management           ## **
** ## utility to help create html documentation. New command descriptions ## **
** ## start with '// !' with the cvar name and continues on each          ## **
** ## subsequent line with '// ?' to describe the command.                ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* -- Built-in CVar definition struct -------------------------------------- */
ConCmdStaticList{{
/* ========================================================================= */
// ! archives
// ? Lists archive objects that are loaded into the game engine.
/* ------------------------------------------------------------------------- */
{ "archives", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Get reference to assets collector class and lock it so it's not changed
const LockGuard lgAssetsSync{ cArchives->MutexGet() };
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("F").Header("D").Header("T").Header("U")
      .Header("FILENAME", false).Reserve(cArchives->size());
// Total resources
uint64_t ullResources = 0;
// Walk through archives
for(const Archive*const aPtr : *cArchives)
{ // Get reference to class and
  const Archive &aRef = *aPtr;
  sTable.DataN(aRef.Serial()).DataN(aRef.ArchiveGetNumFiles())
        .DataN(aRef.ArchiveGetNumDirs()).DataN(aRef.ArchiveGetTotal())
        .DataN(aRef.ArchiveGetInUse()).Data(aRef.NameGet());
  // Add to resources total
  ullResources += aRef.ArchiveGetFileList().size();
} // Show count
cConsole->ConsoleAddLineF("$$ and $.", sTable.Finish(),
  StrPluraliseNum(cArchives->size(), "archive", "archives"),
  StrPluraliseNum(ullResources, "resource", "resources"));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'archives' function
/* ========================================================================= */
// ! areset
// ? Resets the audio interface.
/* ------------------------------------------------------------------------- */
{ "areset", 1, 1, CFL_AUDIO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Reset the audio subsystem and print result of the reset call
cConsole->ConsoleAddLineA("Audio subsystem reset ",
  cAudio->AudioReInit() ? "requested." : "failed.");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'areset' function
/* ========================================================================= */
// ! assets
// ? Lists assets that are loaded into the game engine.
/* ------------------------------------------------------------------------- */
{ "assets", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Size of all blocks
size_t stTotal = 0;
// Number of bytes to show
const size_t stCount = 16;
// Init preview of block in hex and ASCII and reserve memory for it
StdReserved<StdString> strHex{ stCount * 3 }, strAscii{ stCount };
// Memory data
Statistic sTable;
sTable.Header("ID").Header("BYTES").Header("PREVIEW", false)
      .Header("ASCII", false).Header("IDENTIFIER", false)
      .Reserve(cAssets->size());
// Walk mask list and add size of it
for(const Asset *aPtr : *cAssets)
{ // Get reference to class
  const Asset &aRef = *aPtr;
  // Set preview size
  const size_t stMax = UtilMinimum(aRef.MemSize(), stCount);
  // Set id and size
  sTable.DataN(aRef.Serial()).DataN(aRef.MemSize());
  // Clear preview strings
  strHex.clear();
  strAscii.clear();
  // Show first sixteen bytes
  for(size_t stIndex = 0; stIndex < stMax; ++stIndex)
  { // Get character
    const unsigned uChar = aRef.MemReadInt<uint8_t>(stIndex);
    // Add hex of block
    strHex += StrHexFromInt(uChar, 2) + ' ';
    // Put a dot if character is invalid
    if(uChar < ' ') { strAscii += '.'; continue; }
    // Encode the character
    strAscii += static_cast<char>(uChar);
  } // Add padding for characters that don't exist
  for(size_t stIndex = stMax; stIndex < stCount; ++stIndex)
    { strHex += ".. "; strAscii += ' '; }
  // Remove space on hex
  strHex.pop_back();
  // Write line to log
  sTable.Data(strHex).Data(strAscii).Data(aRef.NameGet());
  // Add size of this array to the total size of all arrays
  stTotal += aRef.MemSize();
} // Number of items in buffer. We're not showing data in release mode.
cConsole->ConsoleAddLineF("$$ totalling $.", sTable.Finish(),
  StrPluraliseNum(cAssets->size(), "block", "blocks"),
  StrPluraliseNum(stTotal, "byte", "bytes"));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'assets' function
/* ========================================================================= */
// ! audins
// ? Lists available audio input devices (unused by engine right now).
/* ------------------------------------------------------------------------- */
{ "audins", 1, 1, CFL_AUDIO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Data for device output
Statistic sTable;
sTable.Header("ID").Header("INPUT DEVICE", false)
      .Reserve(cAudio->AudioGetNumCapDevices());
// list audio devices
size_t stDeviceId = 0;
for(const StdString &strName : cAudio->AudioGetCapDevices())
  sTable.DataN(stDeviceId++).Data(strName);
// Output devices
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(stDeviceId, "device.", "devices."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'audins' function
/* ========================================================================= */
// ! audio
// ? Shows information about the currently loaded audio device.
/* ------------------------------------------------------------------------- */
{ "audio", 1, 1, CFL_AUDIO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Write information about current audio device
cConsole->ConsoleAddLineF(
   "Library: OpenAL $; Flags: $ (0x$$$).\n"
   "Playback: $.\n"
   "Sources: $ allocated (Max $ Stereo; $ Mono).",
  cOal->OalGetVersion(),
  StrFromEvalTokens({
    { cOal->FlagIsSet(AFL_INITCONTEXT),     'C' },
    { cOal->FlagIsSet(AFL_INITDEVICE),      'D' },
    { cOal->FlagIsSet(AFL_HRTFREQ),         'h' },
    { cOal->FlagIsSet(AFL_HRTFINIT),        'H' },
    { cOal->FlagIsSet(AFL_INFINITESOURCES), 'S' },
    { cOal->FlagIsSet(AFL_HAVE32FPPB),      'F' },
    { cOal->FlagIsSet(AFL_HAVEENUMEXT),     'X' },
    { cOal->FlagIsSet(AFL_INITIALISED),     'I' },
  }),
  StdIOSHex, cOal->FlagGet(), StdIOSDec,
  cOal->OalGetPlaybackDevice(),
  cSources->size(), cOal->OalGetMaxStereoSources(),
    cOal->OalGetMaxMonoSources());
/* ------------------------------------------------------------------------- */
} },                                   // End of 'audio' function
/* ========================================================================= */
// ! audouts
// ? Lists available audio output devices.
/* ------------------------------------------------------------------------- */
{ "audouts", 1, 1, CFL_AUDIO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Data for device output
Statistic sTable;
sTable.Header("ID").Header("OUTPUT DEVICE", false)
      .Reserve(cAudio->AudioGetNumPbkDevices());
// list audio devices
size_t stDeviceId = 0;
for(const StdString &strName : cAudio->AudioGetPbkDevices())
  sTable.DataN(stDeviceId++).Data(strName);
// Output devices
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(stDeviceId, "device.", "devices."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'audouts' function
/* ========================================================================= */
// ! bins
// ? Lists currently loaded bin objects.
/* ------------------------------------------------------------------------- */
{ "bins", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID", false).Header("WIDTH").Header("HEIGHT").Header("OCCUPANCY")
      .Header("TOTL").Header("USED").Header("FREE").Reserve(cBins->size());
// Walk through bin classes
for(const Bin*const bPtr : *cBins)
{ // Get reference to class and write its data to the table
  const Bin &bRef = *bPtr;
  sTable.DataN(bRef.Serial()).DataN(bRef.DimGetWidth())
        .DataN(bRef.DimGetHeight()).DataN(bRef.BinOccupancy(), 7)
        .DataN(bRef.BinTotal()).DataN(bRef.BinUsed()).DataN(bRef.BinFree());
} // Log counts
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cBins->size(), "bin.", "bins."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'bins' function
/* ========================================================================= */
// ! certs
// ? Lists currently loaded X509 certificates which are populated by the
// ? 'net_castore' cvar on startup.
/* ------------------------------------------------------------------------- */
{ "certs", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Required parser class
using namespace IParser::P;
// Make a table to automatically format our data neatly
Statistic sTable;
sTable.Header("X").Header().Header("FILE", false).Header("C", false)
      .Header("CN", false).Reserve(cSockets->GetCertListSize());
// Get current time
StdTimeT stTime = cmSys.ClockGetTimeSeconds();
// Walk shader list
for(const Certs::X509Pair &xPair : cSockets->GetCertList())
{ // Get if certificate expired
  const bool bExpired = CertIsExpired(xPair.second);
  // Put if expired and the filename on disk
  sTable.Data(StrFromBoolYN(bExpired))
        .DataSD(bExpired ? stTime - CertGetExpiry(xPair.second) :
          CertGetExpiry(xPair.second) - stTime, 1)
        .Data(xPair.first);
  // Split subject key/value pairs. We couldn't split the data if empty
  const ParserString psSubject{
    CertGetSubject(xPair), cCommon->CommonFSlash(), '=' };
  if(psSubject.empty()) { sTable.Data("??").Data("<No sub>"); continue; }
  // Print country and certificate name
  const ParserStringConstIt psciC{ psSubject.find("C") },
                            psciCN{ psSubject.find("CN") };
  sTable.Data(psciC == psSubject.cend() ? "--" : CryptURLDecode(psciC->second))
        .Data(psciCN == psSubject.cend() ?
          cCommon->CommonUnspec() : CryptURLDecode(psciCN->second));
} // Print output and number of root certificates listed
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cSockets->GetCertListSize(),
    "root certificate.", "root certificates."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'certs' function
/* ========================================================================= */
// ! cla
// ? Lists all command-line arguments sent to the process.
/* ------------------------------------------------------------------------- */
{ "cla", 1, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Get list of environment variables
const StrVector &svArgs = cCmdLine->CmdLineGetArgList();
// If parameter was specified?
if(aArgs.size() > 1)
{ // Convert parmeter to number
  const size_t stArg = StrToNum<size_t>(aArgs[1]);
  if(stArg >= svArgs.size())
    return cConsole->ConsoleAddLine("Command line argument index invalid!");
  // Print it and return
  return cConsole->ConsoleAddLine(svArgs[stArg]);
} // Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("ARGUMENT", false).Reserve(svArgs.size());
// Walk through environment variables add them to the statistic object
size_t stCount = 0;
for(const StdString &strArg : svArgs) sTable.DataN(stCount++).Data(strArg);
// Log counts
cConsole->ConsoleAddLineA(sTable.Finish(), StrPluraliseNum(stCount,
  "command line argument.",  "command line arguments."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'cla' function
/* ========================================================================= */
// ! clh
// ? Flushes the historic use of commands entered into the console.
/* ------------------------------------------------------------------------- */
{ "clh", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
cConsole->ConsoleAddLineA(StrPluraliseNum(
  cConsole->ClearInputHistoryReturnSize(),
    "input line cleared.",  "input lines cleared."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'clh' function
/* ========================================================================= */
// ! cls
// ? Flushes the console output buffer.
/* ------------------------------------------------------------------------- */
{ "cls", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
cConsole->Flush();
/* ------------------------------------------------------------------------- */
} },                                   // End of 'cls' function
/* ========================================================================= */
// ! cmds
// ? Shows all the available console commands. You can optionally specify
// ? an argument to partially match the beginning of each command.
/* ------------------------------------------------------------------------- */
{ "cmds", 1, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Build commands list and if commands were matched? Print them all
StdString strMatched;
if(const size_t stMatched = CommandsBuildList(cConsole->GetCmdsList(),
     aArgs.size() > 1 ? aArgs[1] : cCommon->CommonBlankStr(), strMatched))
  cConsole->ConsoleAddLineF("$:$.", StrPluraliseNum(stMatched,
    "matching command", "matching commands"), strMatched);
// No commands matched
else cConsole->ConsoleAddLineF("No match from $.",
  StrPluraliseNum(cConsole->GetCmdsList().size(), "command", "commands"));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'cmds' function
/* ========================================================================= */
// ! con
// ? Dump console information. For reference only.
/* ========================================================================= */
{ "con", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Write console status
cConsole->ConsoleAddLineF("Console flags are currently 0x$$$ ($).\n"
                    "- Output lines: $ (Maximum: $).\n"
                    "- Input commands: $ (Maximum: $).\n"
                    "- Engine commands: $.",
  StdIOSHex, cConsole->FlagGet(), StdIOSDec, StrFromEvalTokens({
    { cConsole->FlagIsSet(CF_IGNOREKEY),   'K' },
    { cConsole->FlagIsSet(CF_AUTOSCROLL),  'A' },
    { cConsole->FlagIsSet(CF_AUTOCOPYCVAR),'C' },
    { cConsole->FlagIsSet(CF_INSERT),      'I' },
    { cConsole->FlagIsSet(CF_ENABLED),     'E' },
    { cConsole->FlagIsSet(CF_LOCKED),      'L' }
  }),
  cConsole->GetOutputCount(), cConsole->GetOutputMaximum(),
  cConsole->GetInputCount(), cConsole->GetInputMaximum(),
  cConsole->GetCmdsList().size());
/* ------------------------------------------------------------------------- */
} },                                   // End of 'con' function
/* ========================================================================= */
// ! conlog
// ? Dumps the entire console backlog to log.
/* ========================================================================= */
{ "conlog", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Copy all the console lines to log and report how many lines we copied
cConsole->ConsoleAddLineA(StrPluraliseNum(cConsole->ToLog(), "line", "lines"),
  " copied to log.");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'conlog' function
/* ========================================================================= */
// ! cpu
// ? Displays information about the processor and how the engine is using it.
/* ========================================================================= */
{ "cpu", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Update cpu usage times
cSystem->SysUpdateCPUUsage();
// Write detected processor information
cConsole->ConsoleAddLineF(
  "$$x$MHz/$ (FMS:$;$;$); Load: $% ($%).\n"
  "Start: $; Limit: $; Last: $; Delay: $/s.\n"
  "Mode: $ ($); TimeOut: $ ($x$); Ticks: $.\n"
  "GC: $; MMul: $; MMin: $; MMaj: $; PFact: $; SMul: $; SSize: $.\n"
  "FPS: $/s; Maximum: $/s; Efficiency: $%.",
    StdIOSFixed, cSystem->CPUCount(), cSystem->CPUSpeed(), cSystem->CPUName(),
      cSystem->CPUFamily(), cSystem->CPUModel(), cSystem->CPUStepping(),
      cSystem->CPUUsage(), cSystem->CPUUsageSystem(),
    cFrame->FrameGetStart(), cFrame->FrameGetLimit(),
      cFrame->FrameGetAccumulator(), cFrame->FrameGetDelay(),
    cMetadata->MetadataGetCoreFlags(), cMetadata->MetadataGetCoreFlagsString(),
      cFrame->FrameGetTimeOut(), cFrame->FrameGetTriggers(),
      cLua->LuaGetOpsInterval(), cFrame->FrameGetTicks(),
    StrFromEvalTokens({
      { cLua->LuaIsGCRunning(),              'R' },
      { cLua->FlagIsSet(LUF_GCGENERATIONAL), 'G' },
      { cLua->FlagIsSet(LUF_GCINCREMENTAL),  'I' },
    }), cLua->LuaGCGetMinorMul(), cLua->LuaGCGetMajorMinor(),
      cLua->LuaGCGetMinorMajor(), cLua->LuaGCGetPauseFactor(),
      cLua->LuaGCGetStepMul(), cLua->LuaGCGetStepSize(),
    cFrame->FrameGetFPS(), cFrame->FrameGetFPSLimit(),
      UtilMakePercentage(cFrame->FrameGetFPS(), cFrame->FrameGetFPSLimit())
);
/* ------------------------------------------------------------------------- */
} },                                   // End of 'cpu' function
/* ========================================================================= */
// ! crash
// ? Simulates a crash by calling abort() also creating a crash log. Only used
// ? to test the crash handling routines. All current unsaved changes will be
// ? permanently lost. You have been warned!
/* ========================================================================= */
{ "crash", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
System::SysCriticalHandler("Requested operation");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'crash' function
/* ========================================================================= */
// ! credits
// ? Shows information about all the contributing libraries to the
// ? engine. Specifying the command without an id number shows the list of
// ? contributors. Specify the id number to show information about that
// ? its accompanying license. Id 0 is always information about the
// ? engine. Data is statically stored and compressed using a 'Codec' class
// ? object inside the executable. The static compressed data is defined as
// ? code inside the 'license.hpp' header file and automatically generated by
// ? the Mhatxotic Engine Project Management Utility parsing all the
// ? 'licenses/*.txt' files.
/* ========================================================================= */
{ "credits", 1, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Do we have a parameter?
if(aArgs.size() > 1)
{  // Get index and show decompressed text for it or invalid
  const size_t stIndex = StrToNum<size_t>(aArgs[1]);
  return cConsole->ConsoleAddLine(stIndex >= cCredits->CreditGetItemCount() ?
    "The specified credit index is invalid!" :
    cCredits->CreditGetItemText(static_cast<CreditEnums>(stIndex)));
} // Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("NAME", false).Header("VERSION")
      .Header("AUTHOR", false).Reserve(cCredits->CreditGetItemCount());
// For each item, show library information
for(const CreditLib &clRef : cCredits->CreditGetLibList())
  sTable.DataN(clRef.GetID()).Data(clRef.GetName()).Data(clRef.GetVersion())
        .DataA(clRef.IsCopyright() ?
    "\xC2\xA9 " : cCommon->CommonBlankStr(), clRef.GetAuthor());
// Show number of libs
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cCredits->CreditGetItemCount(),
    "third-party library.", "third-party libraries."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'credits' function
/* ========================================================================= */
// ! creset
// ? This completely redraw a terminal window if not redrawing correctly.
/* ========================================================================= */
{ "creset", 1, 1, CFL_TEXT, [](const Args &){
/* ------------------------------------------------------------------------- */
// Reset terminal console
cSystem->ForceRedrawTerminal();
// Write success prompt
cConsole->ConsoleAddLineA("Redraw of terminal window requested!");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'credits' function
/* ========================================================================= */
// ! cvars
// ? Disables all the user configurable variables. You can add a 'prefix'
// ? argument to match the first part of the variable. Type the full variable
// ? name to show all the internal data about the variable. Do be careful when
// ? using this command when sharing desktops as this reveal the value even
// ? if the variable is set to 'confidential'.
/* ========================================================================= */
{ "cvars", 1, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
cConsole->ConsoleAddLine(VariablesMakeList(cCVars->CVarsGetVarList(),
  aArgs.size() >= 2 ? aArgs[1] : cCommon->CommonBlankStr()));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'cvars' function
/* ========================================================================= */
// ! cvclr
// ? Purges all currently unrecognised orphan cvars from the database.
/* ========================================================================= */
{ "cvclr", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
cConsole->ConsoleAddLineA(StrPluraliseNum(cCVars->CVarsClean(),
  "cvar", "cvars"), " purged.");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'cvclr' function
/* ========================================================================= */
// ! cvi
// ? Places the value of the specified cvar on the input line.
/* ========================================================================= */
{ "cvi", 2, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
cConsole->SetVarInput(aArgs[1]);
/* ------------------------------------------------------------------------- */
} },                                   // End of 'cvi' function
/* ========================================================================= */
// ! cvload
// ? Replaces the current variable with values from the database.
/* ========================================================================= */
{ "cvload", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
cConsole->ConsoleAddLineA(StrPluraliseNum(cCVars->CVarsLoadFromDatabase(),
  "cvar", "cvars"), " reloaded.");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'cvload' function
/* ========================================================================= */
// ! cvnpk
// ? This function creates a new private key for variables marked as
// ? encrypted using AES128. This is not normally a destructive operation as
// ? all variables are marked to be recommited to the database so encrypted
// ? variables are re-encrypted with the new private key on commit time. If you
// ? use the private key for own purposes then all data using the old private
// ? key will 1destroy all encrypted data using it.
/* ========================================================================= */
{ "cvnpk", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Create the private key and if succeeded? Show the result
if(cSql->SqlCreatePrivateKey())
  cConsole->ConsoleAddLineF("New private key set and $ variables re-encoded!",
    cCVars->CvarsMarkAllEncodedVarsAsCommit());
// Else failed so show the error
else cConsole->ConsoleAddLine("Failed to create new private key!");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'cvnpk' function
/* ========================================================================= */
// ! cvpend
// ? Show pending variables. These are variables that were committed to the
// ? database that have not been registered by LUA. When a variable is
// ? unregistered then the variable is placed back in this pending list.
/* ========================================================================= */
{ "cvpend", 1, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
cConsole->ConsoleAddLine(VariablesMakeList(cCVars->CVarsGetInitialVarList(),
  aArgs.size() >= 2 ? aArgs[1] : cCommon->CommonBlankStr()));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'cvpend' function
/* ========================================================================= */
// ! cvsave
// ? Commit all unsaved variables to the SQLite database in volatile storage.
// ? Variables will be purged if they are already set to the default value.
/* ========================================================================= */
{ "cvsave", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Save to database, get result and report if failed
const size_t stCommitted = cCVars->CVarsSaveToDatabase();
if(stCommitted == StdNPos) cConsole->ConsoleAddLine("Commit failed!");
// Succeeded so report variables committed and purged
else cConsole->ConsoleAddLineA(
  StrPluraliseNum(stCommitted, "cvar", "cvars"), " committed.");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'cvsave' function
/* ========================================================================= */
// ! dir
// ? Shows all the files in the current or specified directory. If the file is
// ? on disk then the file shows as <FS> (FileSystem) but if the file is from
// ? an archive that archive filename and its entry ID number is displayed
// ? instead.
/* ========================================================================= */
{ "dir", 1, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Get relative path if specified or root working directory if not specified
const StdStringView ssvVal{
  aArgs.size() > 1 ? aArgs[1] : cCommon->CommonPeriod() };
// Test if the directory is valid, get and compare result
switch(const ValidResult vrResult = DirValidName(ssvVal))
{ // Continue if valid directory or current directory
  case VR_CURRENT: case VR_OK: break;
  // Error if anything else
  default: return cConsole->ConsoleAddLineF("Cannot check directory '$': $!",
    ssvVal, cDirBase->DirBaseVNRtoStr(vrResult));
} // Enumerate local directories on disk
const Dir dPath{ ssvVal };
// Set directory and get directories and files
const StdStringView ssvDir{
  aArgs.size() > 1 ? aArgs[1] : cCommon->CommonBlank() };
// Directory data we are enumerating
struct Item { const uint64_t ullId, ullSize;
              const StdTimeT stCreate, stModified, stAccess;
              const StdString &strArc; };
using StrItemPair = StdPair<const StdString, const Item>;
using StrItemList = StdMap<StrItemPair::first_type, StrItemPair::second_type>;
StrItemList silDirs, silFiles;
// Get reference to assets collector class and lock it so it's not changed
const LockGuard lgArchivesSync{ cArchives->MutexGet() };
// Iterate through the list
for(const Archive*const aPtr : *cArchives)
{ // Enumerate archive directories
  const Archive &aRef = *aPtr;
  const StrUIntMap &suimDirs = aRef.ArchiveGetDirList();
  for(const StrUIntMapPair &suimpPair : suimDirs)
  { // Skip directory if start of directory does not match
    if(ssvDir != suimpPair.first.substr(0, ssvDir.size())) continue;
    // Get filename, and continue again if it is a sub-directory/file
    StdString strName{ suimpPair.first.substr(ssvDir.size()) };
    StrTrimRef(strName, '/');
    if(strName.find('/') != StdNPos) continue;
    // Add to directory list and increment directory count
    silDirs.insert({ StdMove(strName),
      { suimpPair.second, StdMaxUInt64,
        aRef.ArchiveGetCreatedTime(suimpPair.second),
        aRef.ArchiveGetModifiedTime(suimpPair.second), 0, aRef.NameGet() } });
  } // Enumerate all files in archive
  const StrUIntMap &suimFiles = aRef.ArchiveGetFileList();
  for(const StrUIntMapPair &suimpPair : suimFiles)
  { // Skip file if start of directory does not match
    if(ssvDir != suimpPair.first.substr(0, ssvDir.size())) continue;
    // Get filename, and continue again if it is a sub-directory/file
    StdString strName{ suimpPair.first.substr(ssvDir.size()) };
    StrTrimRef(strName, '/');
    if(strName.find('/') != StdNPos) continue;
    // Add to file list and increment total bytes and file count
    silFiles.insert({ StdMove(strName),
      { suimpPair.second, aRef.ArchiveGetSize(suimpPair.second),
        aRef.ArchiveGetCreatedTime(suimpPair.second),
        aRef.ArchiveGetModifiedTime(suimpPair.second), 0, aRef.NameGet() } });
  }
} // Enumerate local directories and add each entry to file list
for(const DirEntMapPair &dempPair : dPath.GetDirs())
{ // Add to dir list and increment byte and file count
  const DirItem &diDir = dempPair.second;
  silDirs.insert({ StdMove(dempPair.first),
    { diDir.Id(), StdMaxUInt64, diDir.Created(), diDir.Written(),
      diDir.Accessed(), cCommon->CommonBlankStr() } });
} // Enumerate local files
for(const DirEntMapPair &dempPair : dPath.GetFiles())
{ // Add to file list and increment byte and file count
  const DirItem &diFile = dempPair.second;
  silFiles.insert({ StdMove(dempPair.first),
    { diFile.Id(), diFile.Size(), diFile.Created(), diFile.Written(),
      diFile.Accessed(), cCommon->CommonBlankStr() } });
} // Prepare data table for archive display
Statistic sTable;
sTable.Header("#").Header().Header("SIZE").Header().Header("CA").Header("MA")
      .Header("AA").Header("SRC", false).Header("FILENAME", false)
      .Reserve(silDirs.size() + silFiles.size());
// For each directory we found
size_t stIndex = 0;
const StdTimeT ttTime = cmSys.ClockGetTimeSeconds();
for(const StrItemPair &sipPair : silDirs)
{ // Get item data and add directory information
  const Item &itData = sipPair.second;
  sTable.DataN(stIndex++).DataN(itData.ullId).Data(cCommon->CommonDir())
        .Data().DataSD(ttTime - itData.stCreate, 1)
        .DataSD(ttTime - itData.stModified, 1)
        .DataSD(ttTime - itData.stAccess, 1)
        .Data(itData.strArc.empty() ?
          cCommon->CommonFs() : itData.strArc).Data(StdMove(sipPair.first));
} // For each file we found
uint64_t ullBytes = 0;
for(const StrItemPair &sipPair : silFiles)
{ // Get item data and add file information and add to file size
  const Item &itData = sipPair.second;
  sTable.DataN(stIndex++).DataN(itData.ullId).DataN(itData.ullSize)
        .DataB(itData.ullSize).DataSD(ttTime - itData.stCreate, 1)
        .DataSD(ttTime - itData.stModified, 1)
        .DataSD(ttTime - itData.stAccess, 1)
        .Data(itData.strArc.empty() ?
          cCommon->CommonFs() : itData.strArc).Data(StdMove(sipPair.first));
  ullBytes += itData.ullSize;
} // Show summary
cConsole->ConsoleAddLineF("$$ and $ totalling $ ($) in $.",
  sTable.Finish(),
  StrPluraliseNum(silFiles.size(), "files", "files"),
  StrPluraliseNum(silDirs.size(), "dir", "dirs"),
  StrPluraliseNum(ullBytes, "byte", "bytes"),
  StrToBytes(ullBytes),
  StrPluraliseNum(cArchives->size(), "archive", "archives"));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'dir' function
/* ========================================================================= */
// ! env
// ? Show all operating system environment variables at process start.
/* ========================================================================= */
{ "env", 1, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Get list of environment variables
const StrStrMap &ssmEnv = cCmdLine->CmdLineGetEnvList();
// If parameter was specified?
if(aArgs.size() > 1)
{ // Get parameter name and find it
  const StrStrMapConstIt &ssmciVar = ssmEnv.find(aArgs[1]);
  if(ssmciVar == ssmEnv.cend())
    return cConsole->ConsoleAddLine("Environment variable not found!");
  // Print it and return
  cConsole->ConsoleAddLineA(ssmciVar->first, '=', ssmciVar->second);
  return;
} // Text table class to help us write neat output
Statistic sTable;
sTable.Header("VARIABLE").Header("VALUE", false).Reserve(ssmEnv.size());
// Walk through environment variables add them to the statistic object
for(const StrStrMapPair &ssmpVar : ssmEnv)
  sTable.Data(ssmpVar.first).Data(ssmpVar.second);
// Log counts
cConsole->ConsoleAddLineA(sTable.Finish(), StrPluraliseNum(ssmEnv.size(),
  "environment variable.", "environment variables."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'env' function
/* ========================================================================= */
// ! events
// ? Shows the current event queue. This should always be empty.
/* ========================================================================= */
{ "events", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Log event counts
cConsole->ConsoleAddLineF("$ and $.",
  StrPluraliseNum(cEvtMain->EvtCoreSizeSafe(),
    "engine event", "engine events"),
  StrPluraliseNum(cEvtWin->EvtCoreSizeSafe(),
    "window event", "window events"));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'events' function
/* ========================================================================= */
// ! fbos
// ? Shows all created OpenGL frame buffer 'Fbo' object classes created by LUA
// ? including classes used internally by the engine.
/* ========================================================================= */
{ "fbos", 1, 1, CFL_VIDEO, [](const Args &){
/* ------------------------------------------------------------------------- */
const function ShowFboInfo{ [](const Fbo &fRef, Statistic &sTable,
  size_t &stTriangles, size_t &stCommands)
{ // Add to totals
  stTriangles += fRef.FboGetTris();
  stCommands += fRef.FboGetCmds();
  // Show Fbo status
  sTable.DataN(fRef.Serial())
        .DataN(fRef.gluFbo)
        .DataN(fRef.gluFbotex)
        .DataE({{ fRef.LockIsSet(),                'L' },
                { fRef.FboIsTransparencyEnabled(), 'A' },
                { fRef.FboIsClearEnabled(),        'C' }})
        .DataN(fRef.FboGetFilter()).DataN(fRef.DimGetWidth())
        .DataN(fRef.DimGetHeight())
        .DataN(fRef.FboGetStage().CoordsGetX1())
        .DataN(fRef.FboGetStage().CoordsGetY1())
        .DataN(fRef.FboGetStage().CoordsGetX2())
        .DataN(fRef.FboGetStage().CoordsGetY2())
        .DataN(fRef.FboGetTris())
        .DataN(fRef.FboGetCmds())
        .DataN(fRef.FboGetTrisReserved())
        .DataN(fRef.FboGetCmdsReserved())
        .Data(fRef.NameGet());
} };
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("FI").Header("TI").Header("FL").Header("FT")
      .Header("SIZW").Header("SIZH").Header("STX1").Header("STY1")
      .Header("STX2").Header("STY2").Header("TRIS").Header("CMDS")
      .Header("TRES").Header("CRES").Header("IDENTIFIER", false)
      .Reserve(2 + cFbos->size());
// Total triangles and commands
size_t stTriangles = 0, stCommands = 0;
// Show primary Fbo's info
ShowFboInfo(cFboCore->FboCoreGetMain(), sTable, stTriangles, stCommands);
ShowFboInfo(cFboCore->FboCoreGetConsole(), sTable, stTriangles, stCommands);
// Enumerate fbo and video classes and show their infos
for(const Fbo*const fPtr : *cFbos)
  ShowFboInfo(*fPtr, sTable, stTriangles, stCommands);
for(const Video*const vPtr : *cVideos)
  ShowFboInfo(*vPtr, sTable, stTriangles, stCommands);
// Log counts
cConsole->ConsoleAddLineF("$$ totalling $ and $.", sTable.Finish(),
  StrPluraliseNum(2 + cFbos->size(), "framebuffer", "framebuffers"),
  StrPluraliseNum(stTriangles, "triangle", "triangles"),
  StrPluraliseNum(stCommands, "command", "commands"));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'fbos' function
/* ========================================================================= */
// ! files
// ? Shows all created 'File' objects created by LUA.
/* ========================================================================= */
{ "files", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("FLAG").Header("FD").Header("ERRNO")
      .Header("POSITION").Header("LENGTH").Header("FILENAME", false)
      .Reserve(cFiles->size());
// Walk through file classes
for(File*const fPtr : *cFiles)
{ // Get reference to class and write its data to the table
  File &fRef = *fPtr;
  sTable.DataN(fRef.Serial()).DataE({
    { fRef.FStreamOpened(),    'O' }, { fRef.FStreamFErrorSafe(), 'E' },
    { fRef.FStreamIsEOFSafe(), 'X' }
  }).DataN(fRef.FStreamGetIDSafe()).DataN(fRef.FStreamGetErrNo())
    .DataN(fRef.FStreamTellSafe()).DataN(fRef.FStreamSizeSafe())
    .Data(fRef.NameGet());
} // Log counts
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cFiles->size(), "file.", "files."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'files' function
/* ========================================================================= */
// ! find
// ? Finds the specified text in the console log, the log is scrolled to the
// ? position of the occurrence BEGINNING FROM the last log entry. Repeat the
// ? same command to continue the search for the next occurrence.
/* ========================================================================= */
{ "find", 2, 0, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Find text in console backlog and if not found, show message
cConsole->FindText(StrImplode(aArgs, cCommon->CommonSpace(), 1));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'find' function
/* ========================================================================= */
// ! fonts
// ? Shows all created OpenGL 'Font' object classes created by LUA including
// ? classes internally used by the engine.
/* ========================================================================= */
{ "fonts", 1, 1, CFL_VIDEO, [](const Args &){
/* ------------------------------------------------------------------------- */
const function ShowFontInfo{ [](Statistic &sTable, const Font &fRef)
  { sTable.DataN(fRef.Atlas::Serial())
          .DataE({
            { fRef.LockIsSet(),                'L' },
            { fRef.ImageDataIsFontBitmap(),    'B' },
            { fRef.ImageDataIsFontFreeType(),  'T' },
            { fRef.FlagIsSet(FF_USEGLYPHSIZE), 'S' },
            { fRef.FlagIsSet(FF_STROKETYPE2),  'A' },
            { fRef.FlagIsSet(FF_FLOORADVANCE), 'F' },
            { fRef.FlagIsSet(FF_CEILADVANCE),  'C' },
            { fRef.FlagIsSet(FF_ROUNDADVANCE), 'R' }
          })
          .DataN(fRef.ftflExtras.size())
          .DataN(fRef.FontGetCharScale(), 6)
          .DataN(fRef.AtlasOccupancy(), 6)
          .DataN(fRef.FontGetCharCount()).Data(fRef.NameGet()); }
}; // Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("FLAG").Header("SUB").Header("SCALE")
      .Header("TEXOCPCY").Header("CC").Header("NAME", false)
      .Reserve(1 + cFonts->size());
// Include console font
ShowFontInfo(sTable, cConGfx->ConGfxGetFontRef());
// Walk through font classes
for(const Font*const fPtr : *cFonts) ShowFontInfo(sTable, *fPtr);
// Log counts including the static console font class
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cFonts->size() + 1, "font.", "fonts."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'fonts' function
/* ========================================================================= */
// ! ftfs
// ? Shows all created Freetype font 'Ftf' object classes created by LUA
// ? including classes internally used by the engine.
/* ========================================================================= */
{ "ftfs", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("FLAG").Header("GLYPH").Header("FW").Header("FH")
      .Header("DW").Header("DH").Header("STYLE", false).Header("FAMILY", false)
      .Header("FILENAME", false).Reserve(cFtfs->size());
// Walk through ftf classes
for(const Ftf*const fPtr : *cFtfs)
{ // Get reference to class and write its data to the table
  const Ftf &fRef = *fPtr;
  sTable.DataN(fRef.Serial())
        .DataE({
          { fRef.FtfIsLoaded(),  'I' }, { fRef.LockIsSet(),          'L' },
          { fRef.FtfIsOutline(), 'O' }, { fRef.FtfIsStrokerLoaded(), 'S' },
        })
        .DataN(fRef.FtfGetGlyphCount())
        .DataN(fRef.DimGetWidth(),0).DataN(fRef.DimGetHeight(),0)
        .DataN(fRef.duDPI.DimGetWidth()).DataN(fRef.duDPI.DimGetHeight())
        .Data(fRef.FtfGetStyle()).Data(fRef.FtfGetFamily())
        .Data(fRef.NameGet());
} // Log counts
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cFtfs->size(), "ftf.", "ftfs."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'ftfs' function
/* ========================================================================= */
// ! gpu
// ? Shows live information about the OpenGL rendering context.
/* ========================================================================= */
{ "gpu", 1, 1, CFL_VIDEO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Write opengl rendering stats
cConsole->ConsoleAddLineF(
  "Renderer: $ on $.\n"
  "Version: $ by $.\n"
  "$" // Memory (optional)
  "Window: $x$ ($) @ $x$ (*$x$); DFlags: 0x$$.\n"
  "- State: $$ ($); Max: $^2; Viewport: $x$ ($).\n"
  "- Matrix: $x$ ($); Total: $x$ ($).\n"
  "- Stage: $,$,$,$; Fbo: $x$; OFlags: 0x$$.\n"
  "- Triangles: $$/$; Commands: $/$.\n"
  "FPS: $$/s ($/s); Eff: $%; Limit: $.",
  cOgl->OglGetRenderer(), cDisplay->DisplayGetMonitorName(),
  cOgl->OglGetVersion(), cOgl->OglGetVendor(),
  cOgl->FlagIsSet(GFL_HAVEMEM) ?
    StrFormat("Memory: $ mBytes ($ mBytes available).\n",
      cOgl->OglGetVRAMTotal() / 1048576, cOgl->OglGetVRAMFree() / 1048576) :
    cCommon->CommonBlankStr(),
  cInput->DimGetWidth(), cInput->DimGetHeight(),
    StrFromRatio(cInput->DimGetWidth(), cInput->DimGetHeight()),
    cDisplay->DisplayGetWinPosX(), cDisplay->DisplayGetWinPosY(),
    cDisplay->DisplayGetWinScaleWidth(), cDisplay->DisplayGetWinScaleHeight(),
    StdIOSHex, cDisplay->FlagGet(),
  StdIOSDec, cDisplay->DisplayGetFSType(),
    cDisplay->DisplayGetFSTypeString(),
  cOgl->OglMaxTexSize(), cFboCore->DimGetWidth(), cFboCore->DimGetHeight(),
    StrFromRatio(cFboCore->DimGetWidth(), cFboCore->DimGetHeight()),
    cFboCore->FboCoreGetMatrixWidth(), cFboCore->FboCoreGetMatrixHeight(),
    StrFromRatio(cFboCore->FboCoreGetMatrixWidth(),
      cFboCore->FboCoreGetMatrixHeight()),
    cFboCore->FboCoreGetMain().CoordsGetX2(),
    cFboCore->FboCoreGetMain().CoordsGetY2(),
    StrFromRatio(cFboCore->FboCoreGetMain().CoordsGetX2(),
      cFboCore->FboCoreGetMain().CoordsGetY2()),
  cFboCore->FboCoreGetMainStage().CoordsGetX1(),
    cFboCore->FboCoreGetMainStage().CoordsGetY1(),
    cFboCore->FboCoreGetMainStage().CoordsGetX2(),
    cFboCore->FboCoreGetMainStage().CoordsGetY2(),
    cFboCore->FboCoreGetMain().DimGetWidth(),
    cFboCore->FboCoreGetMain().DimGetHeight(),
    StdIOSHex, cOgl->FlagGet(),
  StdIOSDec, cFboCore->FboCoreGetMain().FboGetTris(),
    cFboCore->FboCoreGetMain().FboGetTrisReserved(),
    cFboCore->FboCoreGetMain().FboGetCmds(),
    cFboCore->FboCoreGetMain().FboGetCmdsReserved(),
  StdIOSFixed, cFboCore->FboCoreGetFPS(), cDisplay->DisplayGetRefreshRate(),
  UtilMakePercentage(cFboCore->FboCoreGetFPS(),
    cDisplay->DisplayGetRefreshRate()),
  cOgl->OglGetLimit());
/* ------------------------------------------------------------------------- */
} },                                   // End of 'gpu' function
/* ========================================================================= */
// ! greset
// ? Resets OpenGL without destroying the window
/* ========================================================================= */
{ "greset", 1, 1, CFL_VIDEO, [](const Args &){
/* ------------------------------------------------------------------------- */
cEvtMain->EvtMainRequestGLReInit();
/* ------------------------------------------------------------------------- */
} },                                   // End of 'gpu' function
/* ========================================================================= */
// ! images
// ? Shows all created 'Image' object classes created by LUA including classes
// ? internally used by the engine.
/* ========================================================================= */
{ "images", 1, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// If we have more than one parameter?
if(aArgs.size() == 2)
{ // Get slot data and return if it is a bad slot
  const size_t stId = StrToNum<size_t>(aArgs[1]);
  if(stId >= cImages->size())
    return cConsole->ConsoleAddLine("Invalid image id!");
  const Image &iRef = **StdNext(cImages->cbegin(), static_cast<ssize_t>(stId));
  // If image is dynamic to save memory then there will be no slots
  if(!iRef.ImageDataGetSlotCount())
    return cConsole->ConsoleAddLineF("Image ($) at $ is not dynamic!",
      iRef.NameGet(), stId);
  // Text table class to help us write neat output
  Statistic sTable;
  sTable.Header("SIZX").Header("SIZY").Header("SIZE")
        .Reserve(iRef.ImageDataGetSlotCount());
  // For each slot
  for(const ImageSlot &imdD : iRef.ImageDataGetSlots())
    sTable.DataN(imdD.DimGetWidth()).DataN(imdD.DimGetHeight())
          .DataN(imdD.MemSize());
  // Log texture counts
  return cConsole->ConsoleAddLineF("$$ in $.", sTable.Finish(),
    StrPluraliseNum(iRef.ImageDataGetSlotCount(), "slot", "slots"),
      iRef.NameGet());
} // Text table class to help us write neat output
Statistic sTable;
sTable.Header("#").Header("ID").Header("FLAG", false).Header("SIZW")
      .Header("SIZH").Header("BI").Header("B").Header("S").Header("ALLOC")
      .Header("TYPE", false).Header("NAME", false).Reserve(cImages->size());
// Walk through image classes
size_t stIndex = 0;
for(const Image*const iPtr : *cImages)
{ // Get reference to class and write its data to the table
  const Image &iRef = *iPtr;
  sTable.DataN(stIndex++).DataN(iRef.Serial()).DataE({
    { iRef.LockIsSet(),                  'L' },
    { iRef.ImageDataIsDynamic(),         'D' },
    { iRef.ImageDataIsPurposeFont(),     'F' },
    { iRef.ImageDataIsPurposeImage(),    'I' },
    { iRef.ImageDataIsPurposeTexture(),  'T' },
    { iRef.ImageDataIsLoadAsPNG(),       '0' },
    { iRef.ImageDataIsLoadAsJPEG(),      '1' },
    { iRef.ImageDataIsLoadAsGIF(),       '2' },
    { iRef.ImageDataIsLoadAsDDS(),       '3' },
    { iRef.ImageDataIsLoadAsWEBP(),      '4' },
    { iRef.ImageDataIsConvertAtlas(),    'a' },
    { iRef.ImageDataIsActiveAtlas(),     'A' },
    { iRef.ImageDataIsConvertReverse(),  's' },
    { iRef.ImageDataIsActiveReverse(),   'S' },
    { iRef.ImageDataIsConvertRGB(),      'u' },
    { iRef.ImageDataIsActiveRGB(),       'U' },
    { iRef.ImageDataIsConvertRGBA(),     'x' },
    { iRef.ImageDataIsActiveRGBA(),      'X' },
    { iRef.ImageDataIsConvertBGROrder(), 'y' },
    { iRef.ImageDataIsActiveBGROrder(),  'Y' },
    { iRef.ImageDataIsConvertBinary(),   'b' },
    { iRef.ImageDataIsActiveBinary(),    'B' },
    { iRef.ImageDataIsConvertRGBOrder(), 'z' },
    { iRef.ImageDataIsActiveRGBOrder(),  'Z' },
    { iRef.ImageDataIsConvertGPUCompat(),'g' },
    { iRef.ImageDataIsActiveGPUCompat(), 'G' },
    { iRef.ImageDataIsCompressed(),      'C' },
    { iRef.ImageDataIsPalette(),         'P' },
    { iRef.ImageDataIsMipmaps(),         'M' },
    { iRef.ImageDataIsReversed(),        'R' },
  }).DataN(iRef.DimGetWidth()).DataN(iRef.DimGetHeight())
    .DataN(iRef.ImageDataGetBitsPerPixel())
    .DataN(iRef.ImageDataGetBytesPerPixel())
    .DataN(iRef.ImageDataGetSlotCount()).DataN(iRef.ImageDataGetAlloc())
    .Data(ImageLibGetPixelFormat(iRef.ImageDataGetPixelType()))
    .Data(iRef.NameGet());
} // Log texture counts
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cImages->size(), "image.", "images."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'images' function
/* ========================================================================= */
// ! imgfmts
// ? Shows all the supported image codec formats supported by the engine.
/* ========================================================================= */
{ "imgfmts", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("FL").Header("EXT").Header("NAME", false)
      .Reserve(cImageLibs->size());
// For each plugin
for(const ImageLib*const ilPtr : *cImageLibs)
{ // Get reference to class and write its data to the table
  const ImageLib &ilRef = *ilPtr;
  sTable.DataN(ilRef.Serial()).DataE({
    { ilRef.HaveDecoder(), 'L' }, { ilRef.HaveEncoder(),  'S' }
  }).Data(ilRef.GetExt()).Data(ilRef.GetName());
} // Log total plugins
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cImageLibs->size(), "format.", "formats."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'imgfmts' function
/* ========================================================================= */
// ! input
// ? Displays live game controller information.
/* ========================================================================= */
{ "input", 1, 2, CFL_VIDEO, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Required joystick namespaces
using namespace IJoyAxis::P;           using namespace IJoyButton::P;
using namespace IJoyInfo::P;           using namespace IJoystick::P;
// If argument specified
if(aArgs.size() > 1)
{ // Convert parmeter to number
  const size_t stArg = StrToNum<size_t>(aArgs[1]);
  if(stArg >= cInput->JoyGetCount())
    return cConsole->ConsoleAddLine("Joystick index argument invalid!");
  // Get joystick information and return if not connected
  const JoyInfo &jiRef = cInput->JoyGet(stArg);
  if(jiRef.JoyIsDisconnected())
    return cConsole->ConsoleAddLine("Joystick is not being polled right now!");
  // Build axis state data
  Statistic sAxes;
  // Buffered headers
  StdForEach(seq, jiRef.JoyAxisListBegin(), jiRef.JoyAxisListEnd(),
    [&sAxes](const JoyAxisInfo &jaiRef)
  { sAxes.Header(StrFormat("BA$$$$", StdIOSSetWidth(2), StdIOSRight,
      StdIOSSetFill('0'), jaiRef.AxisGetId()), true); });
  // Unbuffered headers
  StdForEach(seq, jiRef.JoyAxisListBegin(), jiRef.JoyAxisListEnd(),
    [&sAxes](const JoyAxisInfo &jaiRef)
  { sAxes.Header(StrFormat("UA$$$$", StdIOSSetWidth(2), StdIOSRight,
      StdIOSSetFill('0'), jaiRef.AxisGetId()), true); });
  // Reserve memory for data entries
  sAxes.Reserve(jiRef.JoyAxisListCount() * 2);
  // Buffered state
  StdForEach(seq, jiRef.JoyAxisListBegin(), jiRef.JoyAxisListEnd(),
    [&sAxes](const JoyAxisInfo &jaiRef)
  { sAxes.DataN(jaiRef.AxisGetBufferedState()); });
  // Unbuffered state
  StdForEach(seq, jiRef.JoyAxisListBegin(), jiRef.JoyAxisListEnd(),
    [&sAxes](const JoyAxisInfo &jaiRef)
  { sAxes.DataN(jaiRef.AxisGetUnbufferedState(), 1); });
  // Build button state data
  Statistic sButtons;
  // Buffered headers
  StdForEach(seq, jiRef.JoyButtonListBegin(), jiRef.JoyButtonListEnd(),
    [&sButtons](const JoyButtonInfo &jbiRef)
  { sButtons.Header(StrFormat("B$$$$", StdIOSSetWidth(2), StdIOSRight,
      StdIOSSetFill('0'), jbiRef.ButtonGetId()), true); });
  // Reserve memory for data entries
  sButtons.Reserve(jiRef.JoyButtonListCount());
  // Buffered state
  StdForEach(seq, jiRef.JoyButtonListBegin(), jiRef.JoyButtonListEnd(),
    [&sButtons](const JoyButtonInfo &jbiRef)
  { sButtons.DataN(jbiRef.ButtonGetState()); });
  // Dump to console output and return
  return cConsole->ConsoleAddLineF("$$Data for $ '$' at index $.",
    sAxes.Finish(), sButtons.Finish(), jiRef.JoyGetGamepadOrJoystickString(),
    jiRef.NameGet(), stArg);
} // Make a table to automatically format our data neatly
Statistic sTable;
sTable.Header("ID").Header("FL").Header("AX").Header("BT")
      .Header("GUID", false).Header("NAME", false)
      .Header("IDENT", false).Reserve(cInput->JoyGetCount());
// For each joystick
const JoyList &jlList = cInput->JoyListGet();
for(const JoyInfo &jiRef : jlList)
{ // If joystick is disconnected and joystick name was empty then ignore it.
  if(jiRef.JoyIsDisconnected() && jiRef.NameIsNotSet()) continue;
  // Store joystick data in table, even if disconnected showing last data.
  sTable.DataN(jiRef.JoyGetId()).DataE({
    { jiRef.JoyIsGamepad(), 'G' }, { jiRef.JoyIsConnected(), 'C' }
  }).DataN(jiRef.JoyAxisListCount()).DataN(jiRef.JoyButtonListCount())
    .Data(jiRef.JoyGUID()).Data(jiRef.JoyGamePadName())
    .Data(jiRef.NameGet());
} // Print totals.
cConsole->ConsoleAddLineF("$$ connected ($ supported).\n"
                          "Input flags are $.",
  sTable.Finish(),
    StrPluraliseNum(cInput->JoyGetConnected(), "input", "inputs"),
    jlList.size(), StrFromEvalTokens({
      { cGlFW->WinIsLockKeyModsInputModeEnabled(),        'K' },
      { cGlFW->WinIsRawMouseInputModeEnabled(),           'R' },
      { cGlFW->WinIsStickyKeysInputModeEnabled(),         'S' },
      { cGlFW->WinIsStickyMouseButtonsInputModeEnabled(), 'B' },
      { cInput->FlagIsSet(IF_CLAMPMOUSE),                 'L' },
      { cInput->FlagIsSet(IF_CURSOR),                     'C' },
      { cInput->FlagIsSet(IF_FSTOGGLER),                  'F' },
      { cInput->FlagIsSet(IF_INITEVENTS),                 'E' },
      { cInput->FlagIsSet(IF_MOUSEFOCUS),                 'M' },
      { cInput->FlagIsSet(IF_POLLJOYSTICKS),              'P' },
      { cInput->FlagIsSet(IF_RESTORE),                    'O' },
    }), StdIOSHex);
/* ------------------------------------------------------------------------- */
} },                                   // End of 'input' function
/* ========================================================================= */
// ! jsons
// ? Shows all created 'Json' object classes created by LUA.
/* ========================================================================= */
{ "jsons", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Print totals
cConsole->ConsoleAddLineA(StrPluraliseNum(cJsons->size(), "json.", "jsons."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'jsons' function
/* ========================================================================= */
// ! lcalc
// ? Performs a simple calculation using LUA.
/* ========================================================================= */
{ "lcalc", 2, 0, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
cConsole->ConsoleAddLine(cLua->LuaCompileStringAndReturnResult(
  StrFormat("return $", StrImplode(aArgs, cCommon->CommonSpace(), 1))));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lcalc' function
/* ========================================================================= */
// ! lcmds
// ? Shows all created 'Command' object classes created by LUA.
/* ========================================================================= */
{ "lcmds", 1, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Build LUA commands list and if commands were matched? Print them all
StdString strMatched;
if(const size_t stMatched = CommandsBuildList(cCommands->lcmMap,
     aArgs.size() > 1 ? aArgs[1] : cCommon->CommonBlankStr(), strMatched))
  cConsole->ConsoleAddLineF("$:$.", StrPluraliseNum(stMatched,
    "matching LUA command", "matching LUA commands"), strMatched);
// No LUA commands matched
else cConsole->ConsoleAddLineF("No match from $.",
  StrPluraliseNum(cConsole->GetCmdsList().size(),
    "LUA command", "LUAa commands"));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lcmds' function
/* ========================================================================= */
// ! lend
// ? Destroys the current sandbox and initialises a new one. Note that there
// ? will be a delay if the 'Core.OnEnd()' callback is used. If the callback
// ? function used is blocking this command then using the command a second
// ? time will force destruction.
/* ========================================================================= */
{ "lend", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Reinit lua and inform user of the result
cConsole->ConsoleAddLine(cLua->LuaTryEventOrForce(EMC_LUA_END) ?
  "Bypassing guest end routine and going stand-by!" :
  "Asking guest to end execution and going stand-by.");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lend' function
/* ========================================================================= */
// ! lexec
// ? Executes the specified LUA command in the current sandbox. You can also
// ? use the 'return' prefix and the result will be shown when the command has
// ? finished executing.
/* ========================================================================= */
{ "lexec", 2, 0, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
cConsole->ConsoleAddLine(cLua->LuaCompileStringAndReturnResult(
  StrImplode(aArgs, cCommon->CommonSpace(), 1)));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lexec' function
/* ========================================================================= */
// ! lfuncs
// ? Shows all created 'LuaFunc' object classes created by the engine. These
// ? are for reference only and cannot be interacted with directly with LUA.
/* ========================================================================= */
{ "lfuncs", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Make a table to automatically format our data neatly
Statistic sTable;
sTable.Header("ID").Header("FLAG").Header("DATA", false).Header("MID")
      .Header("SID").Header("NAME", false).Reserve(cLuaFuncs->size());
// Walk Lua function list
for(const LuaFunc*const lfPtr : *cLuaFuncs)
{ // Get Lua function
  const LuaFunc &lfRef = *lfPtr;
  // Put on stack
  lfRef.LuaFuncPushFuncOrBlank();
  // Print totals info
  sTable.DataN(lfRef.Serial())
        .Data(LuaUtilGetStackTokens(cLuaFuncs->LuaRefGetState(), -1))
        .Data(LuaUtilGetStackType(cLuaFuncs->LuaRefGetState(), -1))
        .DataN(lfRef.LuaFuncGet()).DataN(lfRef.LuaFuncGetSaved())
        .Data(lfRef.NameGet());
  // Remove what we pushed
  LuaBaseRemove(cLuaFuncs->LuaRefGetState(), -1);
} // Number of items in buffer
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cLuaFuncs->size(), "function.", "functions."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lfuncs' function
/* ========================================================================= */
// ! lg
// ? Prints the entire listing of variables and functions in the LUA global
// ? registry index (otherwise known as the '_G' table).
/* ========================================================================= */
{ "lg", 1, 0, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Get lua state
lua_State*const lS = cLua->LuaGetState();
// Save stack position and restore it when this function call completes. We
// do this because we could write any number of values to the stack
// depending on how many child variables the user specifies. This simple
// class creation simplifies the cleanup process.
const LuaStackSaver lssSaved{ lS };
// We need free items on the stack, leave empty if not
if(!LuaBaseCheckStack(lS, aArgs.size()))
  return cConsole->ConsoleAddLine("Too many path components!");
// Get iterator to second argument. First is actually the command name. The
// second argument in this instance is the root table name in globals.
// Store if we have arguments and if we have them?
StrVectorConstIt svciIt{ StdNext(aArgs.cbegin()) };
if(svciIt != aArgs.cend())
{ // Get root table
  const StdString &strRoot = *svciIt;
  if(strRoot.empty()) return cConsole->ConsoleAddLine("Empty table name!");
  // Push variable specified on command line and if it's not a table?
  // Tell user the table is invalid and return
  LuaBaseGetGlobal(lS, strRoot.data());
  if(!LuaBaseIsTable(lS, -1))
    return cConsole->ConsoleAddLineF("Table '$' $!", strRoot,
      LuaBaseIsNil(lS, -1) ? "does not exist" : "is not valid");
  // Save index so we can keep recursing the same table and check if each
  // remaining argument is a table until we reach no more arguments.
  for(const int iIndex = LuaBaseGetTop(lS); ++svciIt != aArgs.cend();)
  { // Get name of parameter and if it's empty? Return empty sub-table
    const StdString &strParam = *svciIt;
    if(strParam.empty())
      return cConsole->ConsoleAddLine("Empty sub-table name!");
    // ...and if its a valid number?
    if(StrIsInt(strParam))
    { // Get value by index and keep searching for more tables
      LuaBaseRawGetI(lS, -1, StrToNum<lua_Integer>(strParam));
      if(LuaBaseIsTable(lS, -1)) continue;
      // Restore where we were in the stack
      LuaBaseSetTop(lS, iIndex);
    } // Find subtable. It must be a table
    LuaBaseGetField(lS, -1, strParam.data());
    if(LuaBaseIsTable(lS, -1)) continue;
    // Tell user the table is invalid and return
    return cConsole->ConsoleAddLineF("Sub-table '$' $!", strParam,
      LuaBaseIsNil(lS, -1) ? "does not exist" : "is not valid");
  }
} // Push global namspace
else LuaBasePushGlobalsTable(lS);
// Items for sorting (Name, Value, Tokens)
using StrStrPairMapPair = StdPair<const StdString, const StrStrMapPair>;
using StrStrPairMap =
  StdMap<StrStrPairMapPair::first_type, StrStrPairMapPair::second_type>;
StrStrPairMap ssmpmMap;
// Make sure theres two elements
for(LuaBasePushNil(lS);
    LuaBaseNext(lS, -2);
    LuaBaseRemove(lS, -1))
{ // Index is an integer? Create item info struct and add to list
  if(LuaBaseIsInt(lS, -2))
    ssmpmMap.insert({ StrFromNum(LuaBaseToInt(lS, -2)),
      { LuaUtilGetStackType(lS, -1), LuaUtilGetStackTokens(lS, -1) } });
  // For everything else. Create item info struct and add to list
  else ssmpmMap.insert({ LuaBaseToStr<char>(lS, -2),
    { LuaUtilGetStackType(lS, -1), LuaUtilGetStackTokens(lS, -1) } });
} // Build string to output
Statistic sTable;
sTable.Header("FLAG").Header("NAME", false).Header("VALUE", false)
      .Reserve(ssmpmMap.size());
for(const StrStrPairMapPair &sspmpPair : ssmpmMap)
  sTable.Data(sspmpPair.second.second).Data(sspmpPair.first)
        .Data(sspmpPair.second.first);
// Print number of items
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(ssmpmMap.size(), "item.", "items."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lg' function
/* ========================================================================= */
// ! lgc
// ? Performs full garbage collection. The amount of memory recovered is
// ? displayed in the command output.
/* ========================================================================= */
{ "lgc", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Free data and get bytes freed, if there are any? Report them
if(const size_t stT = cLua->LuaGarbageCollect())
  cConsole->ConsoleAddLineF("$ bytes ($) freed.", stT, StrToBytes(stT));
// No unreferenced objects were freed
else cConsole->ConsoleAddLine("No unreferenced memory!");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lgc' function
/* ========================================================================= */
// ! log
// ? Dumps the entire engine log to console. If the 'log_file' cvar is changed
// ? then there will be no command output.
/* ========================================================================= */
{ "log", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Colours for log levels
using LogLevelColours = StdArray<const ConColour, LH_MAX>;
const LogLevelColours llcLookup{
  COLOUR_LBLUE  /* LH_CRITICAL */, COLOUR_LRED   /* LH_ERROR    */,
  COLOUR_YELLOW /* LH_WARNING  */, COLOUR_WHITE  /* LH_INFO     */,
  COLOUR_LGRAY  /* LH_DEBUG    */
};
// Get reference to log class and lock it so it's not changed
cLog->MutexCall([&llcLookup](){
  // If logging to a file or device?
  if(cLog->FStreamOpened())
  { // If logging to a device?
    if(cLog->FStreamIsHandleStd())
      // Write logging to device name
      cConsole->ConsoleAddLineF("Logging to device '$'.", cLog->NameGet());
    // Logging to a file so show it and byte position
    else cConsole->ConsoleAddLineF("Logging to file '$' ($ bytes; $).",
      cLog->NameGet(), cLog->FStreamTell(),
      StrToReadableBytes(cLog->FStreamTell(), 2));
    // Done
    return;
  } // For each log line. Add the line to console buffer
  for(const LogLine &llRef : *cLog)
    cConsole->ConsoleAddLineF(llcLookup[llRef.lhlLevel], "[$$$] $",
      StdIOSFixed, StdIOSSetPrecision(6), llRef.dTime, llRef.strLine);
  // Number of items in buffer
  cConsole->ConsoleAddLineA(StrPluraliseNum(cLog->size(), "line.", "lines."));
});
/* ------------------------------------------------------------------------- */
} },                                   // End of 'log' function
/* ========================================================================= */
// ! logclr
// ? Clears the entire backlog.
/* ========================================================================= */
{ "logclr", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Lock access to the log
cLog->MutexCall([](){
  // Ignore if not empty
  if(cLog->empty()) return cConsole->ConsoleAddLine("No log lines to clear!");
  // Get log lines count
  const size_t stCount = cLog->size();
  // Clear the log
  cLog->Clear();
  // Say we cleared it
  cConsole->ConsoleAddLineA(StrPluraliseNum(stCount,
    "log line cleared.", "log lines cleared."));
});
/* ------------------------------------------------------------------------- */
} },                                   // End of 'logclr' function
/* ========================================================================= */
// ! lpause
// ? Requests to pause the engine.
/* ========================================================================= */
{ "lpause", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
cLua->LuaRequestPause(true);
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lpause' function
/* ========================================================================= */
// ! lreset
// ? Performs an 'lreset' destroying the current sandbox, creates a new one and
// ? then re-executes the starting script.
/* ========================================================================= */
{ "lreset", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Reinit lua and inform user of the result
cConsole->ConsoleAddLine(cLua->LuaTryEventOrForce(EMC_LUA_REINIT) ?
  "Bypassing guest end routine and restarting execution!" :
  "Asking guest to end execution and restarting execution.");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lreset' function
/* ========================================================================= */
// ! lresume
// ? Resumes LUA sandbox execution after using 'lpause' or after an error
// ? occurs. Only errors from asynchronous events are usually recoverable.
/* ========================================================================= */
{ "lresume", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
cEvtMain->EvtCoreAdd(EMC_LUA_RESUME);
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lresume' function
/* ========================================================================= */
// ! lstack
// ? Shows all the variables and functions in the current LUA calling stack.
// ? This should normally be empty and if it is not then there is an internal
// ? problem where it did not get cleaned up. Please report this if so with
// ? reproduction steps if you can.
/* ========================================================================= */
{ "lstack", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Get lua state
lua_State*const lS = cLua->LuaGetState();
// Get number of items in stack
const int iCount = LuaBaseGetTop(lS);
// Setup output spreadsheet
Statistic sTable;
sTable.Header("ID").Header("FLAG").Header("NAME", false).Header("VALUE")
      .Reserve(static_cast<size_t>(iCount));
// Enumerate each stack element (1 is the first item)
for(int iIndex = 1; iIndex <= iCount; ++iIndex)
  sTable.DataN(iIndex)
        .Data(LuaUtilGetStackTokens(lS, iIndex))
        .DataN(-(iCount - (iIndex + 1)))
        .Data(LuaUtilGetStackType(lS, iIndex));
// Print number of element
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(iCount, "element.", "elements."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lstack' function
/* ========================================================================= */
// ! lvars
// ? Shows all created 'Variable' object classes created by LUA.
/* ========================================================================= */
{ "lvars", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Formatted output. Can assume all variables will be printed
Statistic sTable;
sTable.Header("FLAGS").Header("NAME", false).Header("VALUE", false)
      .Reserve(cVariables->size());
// Write information for each lua variable
for(Variable*const vPtr : *cVariables)
  VariablesMakeInformationTokens(sTable, vPtr->Data());
// Show matches
cConsole->ConsoleAddLineF("$$ Lua cvars.",
  sTable.Finish(), cVariables->size());
/* ------------------------------------------------------------------------- */
} },                                   // End of 'lvars' function
/* ========================================================================= */
// ! masks
// ? Shows all created 'Mask' object classes created by LUA.
/* ========================================================================= */
{ "masks", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("WIDTH").Header("HEIGHT").Header("TOTAL")
      .Header("ALLOC").Header("NAME", false).Reserve(cMasks->size());
// Walk mask list
for(const Mask*const mPtr : *cMasks)
{ // Get reference to class and write its data to the table
  const Mask &mRef = *mPtr;
  sTable.DataN(mRef.Serial()).DataN(mRef.DimGetWidth())
        .DataN(mRef.DimGetHeight()).DataN(mRef.size())
        .DataN(mRef.MaskGetAlloc()).Data(mRef.NameGet());
} // Output data
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cMasks->size(), "mask.", "masks."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'masks' function
/* ========================================================================= */
// ! mem
// ? Shows current memory information. Memory used by LUA, SQL, the engine,
// ? the GPU memory (with compatible nVidia or ATI/AMD devices) and the
// ? operating system.
/* ========================================================================= */
{ "mem", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Update counters
cSystem->UpdateMemoryUsageData();
// Precalculate lua and sql usage.
const size_t stUsage = LuaUtilGetUsage(cLua->LuaGetState()),
             stSqlUse = SqlHeapUsed();
// Report lua and sql memory usage
Statistic sTable;
sTable.Header("BYTES", true).Header()
      .Header("COMPONENT", false).DupeHeader()
      .Reserve(6)
      .DataN(stUsage).DataB(stUsage).Data("Lua usage")
      .DataN(stSqlUse).DataB(stSqlUse).Data("SQLite usage")
// Print rest of information
      .DataN(cSystem->RAMProcUse()).DataB(cSystem->RAMProcUse())
      .Data("Process usage")
      .DataN(cSystem->RAMProcPeak()).DataB(cSystem->RAMProcPeak())
      .Data ("Process peak usage")
// Using 32-bits?
#if defined(X86)
// The engine can allocate up to 4GB in a 32-bit process
      .DataN(cSystem->RAMFree32()).DataB(cSystem->RAMFree32())
      .Data("Engine available").DataN(cSystem->RAMFree())
      .DataB(cSystem->RAMFree()).Data("System free")
#else
// Using 64-bits? Show 64-bit specific data
      .DataN(cSystem->RAMFree()).DataB(cSystem->RAMFree()).Data("System free")
#endif
// Report system memory info
      .DataN(cSystem->RAMUsed()).DataB(cSystem->RAMUsed())
      .Data("System usage").DataN(cSystem->RAMTotal())
      .DataB(cSystem->RAMTotal()).Data("System total");
// If have video memory reporting?
if(cOgl->FlagIsSet(GFL_HAVEMEM))
{ // Get VRAM info
  const uint64_t ullAvail = cOgl->OglGetVRAMFree(),
                 ullTotal = cOgl->OglGetVRAMTotal(),
                 ullUsed = ullTotal - ullAvail;
  // Report system memory info
  sTable.DataN(ullAvail).DataB(ullAvail).Data("Renderer free")
        .DataN(ullUsed).DataB(ullUsed).Data("Renderer usage")
        .DataN(ullTotal).DataB(ullTotal).Data("Renderer total");
} // Output all the data we built up
cConsole->ConsoleAddLine(sTable.Finish(false));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'mem' function
/* ========================================================================= */
// ! mlist
// ? Shows all the detected monitors on the system.
/* ========================================================================= */
{ "mlist", 1, 1, CFL_VIDEO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Header (to be printed twice)
Statistic sTable;
sTable.Header("ID").Header("A").Header("POSX").Header("POSY").Header("HORI")
      .Header("VERT").Header("RATIO").Header("RD").Header("GD").Header("BD")
      .Header("TD").Header("HTZ").Header("DWIN").Header("DHIN").Header("SIZE")
      .Header("NAME", false).Reserve(cDisplay->MonitorsCount());
// Walk the monitors list
StdForEach(seq, cDisplay->MonitorsBegin(), cDisplay->MonitorsEnd(),
  [&sTable](const GlFWMonitor &gfwmRef)
{ // Get reference to class and write its data to the table
  const GlFWRes &gfwrRef = gfwmRef.Primary();
  sTable.DataN(gfwmRef.Index())
        .Data(StrFromBoolYN(&gfwmRef == cDisplay->DisplayGetSelectedMonitor()))
        .DataN(gfwmRef.CoordGetX()).DataN(gfwmRef.CoordGetY())
        .DataN(gfwrRef.Width()).DataN(gfwrRef.Height())
        .Data(StrFromRatio(gfwrRef.Width(), gfwrRef.Height()))
        .DataN(gfwrRef.Red()).DataN(gfwrRef.Green()).DataN(gfwrRef.Blue())
        .DataN(gfwrRef.Depth()).DataN(gfwrRef.Refresh())
        .DataN(gfwmRef.WidthInch(), 1).DataN(gfwmRef.HeightInch(), 1)
        .DataN(gfwmRef.DiagonalInch(), 1).Data(gfwmRef.Name());
}); // Write total monitors found
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cDisplay->MonitorsCount(), "monitor", "monitors"),
    " detected.");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'mlist' function
/* ========================================================================= */
// ! mods
// ? Show all the loaded modules by the engine and operating system at
// ? startup. On Windows, these are '.dll' files, '.dylib' files on MacOS and
// ? '.so' shared objects on Linux.
/* ========================================================================= */
{ "mods", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Make a table to automatically format our data neatly
Statistic sTable;
sTable.Header("DESCRIPTION").Header("VERSION", false).Header("VENDOR", false)
      .Header("MODULE", false).Reserve(cSystem->size());
 // Re-enumerate modules
cSystem->EnumModules();
// list modules
for(const SysModMapPair &smmpPair : *cSystem)
{ // Get reference to class and write its data to the table
  const SysModuleData &smdRef = smmpPair.second;
  sTable.DataOR(smdRef.GetDesc(), cCommon->CommonUnspec())
        .DataOR(smdRef.GetVersion(), cCommon->CommonUnspec())
        .DataOR(smdRef.GetVendor(), cCommon->CommonUnspec())
        .Data(smdRef.GetFull());
} // Finished enumeration of modules
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cSystem->size(), "module.", "modules."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'mods' function
/* ========================================================================= */
// ! objs
// ? Shows how many class objects are loaded into the engine. You can use the
// ? 'obj_*' cvars to limit these values.
/* ========================================================================= */
{ "objs", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Typedefs for building memory usage data
struct MemoryUsageItem{
  const StdStringView &strName; size_t stCount, stBytes; }
    muiTotal{ cCommon->CommonBlankStr(), 0, 0 };
using MemoryUsageItems = StdList<MemoryUsageItem>;
// Helper macros so there is not as much spam
#define MSSX(s,c) { c->NameGet(), \
                    c->CollectorCount(), \
                    c->CollectorCount() * sizeof(s) }
#define MSS(x) MSSX(x, c##x##s)
// Build memory usage items database
const MemoryUsageItems muiList{ {
  MSS(Archive),  MSS(Asset),   MSSX(Atlas, cAtlases),      MSS(Bin),
  MSS(Clip),     MSS(Command), MSS(Fbo),      MSS(File),   MSS(Font),
  MSS(Ftf),      MSS(Image),   MSS(ImageLib), MSS(Json),   MSS(LuaFunc),
  MSS(Mask),     MSS(Palette), MSS(Pcm),      MSS(PcmLib), MSS(Sample),
  MSS(Shader),   MSS(Socket),  MSS(Source),   MSS(Sql),    MSS(SShot),
  MSS(Stat),     MSS(Stream),  MSS(Texture),  MSS(Thread), MSS(Url),
  MSS(Variable), MSS(Video)
} };
// Done with these macros
#undef MSS
#undef MSSX
// Prepare statistics data
Statistic stData;
stData.Header("TYPE").Header("#").Header("CMEM").Header().DupeHeader(2)
      .Reserve(11);
// Add entries
for(const MemoryUsageItem &muiRef : muiList)
{ // Add sizes to total
  muiTotal.stCount += muiRef.stCount;
  muiTotal.stBytes += muiRef.stBytes;
  // Add data to table
  stData.Data(muiRef.strName).DataN(muiRef.stCount).DataN(muiRef.stBytes)
        .DataF("($)", StrToBytes(muiRef.stBytes, 0));
} // Display output to user
cConsole->ConsoleAddLineF("$$ totalling $ ($).", stData.Finish(),
  StrPluraliseNum(muiTotal.stCount, "object", "objects"),
  StrPluraliseNum(muiTotal.stBytes, "byte", "bytes"),
  StrToBytes(muiTotal.stBytes, 0));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'objs' function
/* ========================================================================= */
// ! oglext
// ? Specify an OpenGL extension to test if that extension is supported by your
// ? rendering driver.
/* ========================================================================= */
{ "oglext", 2, 2, CFL_VIDEO, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Get extension name and output if the extension is supported
const StdString &strExtName = aArgs[1];
cConsole->ConsoleAddLineF(
  "Extension '$' is$ supported by the selected graphics device.",
    strExtName, GlFWBaseExtensionSupported(strExtName.data()) ?
      cCommon->CommonBlank() : " NOT");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'oglext' function
/* ========================================================================= */
// ! oglfunc
// ? Specify an OpenGL function to test if that function is supported by your
// ? rendering driver.
/* ========================================================================= */
{ "oglfunc", 2, 2, CFL_VIDEO, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Get function name and output if the function is supported
const StdString &strFunction = aArgs[1];
cConsole->ConsoleAddLineF(
  "Function '$' is$ supported by the selected graphics device.",
    strFunction, GlFWProcExists(strFunction.data()) ?
      cCommon->CommonBlankStr() : " NOT");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'oglfunc' function
/* ========================================================================= */
// ! palettes
// ? Shows all created 'Palette' object classes created by LUA.
/* ========================================================================= */
{ "palettes", 2, 2, CFL_VIDEO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Print totals
cConsole->ConsoleAddLineA(StrPluraliseNum(cPalettes->size(),
  "palette.", "palettes."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'palettes' function
/* ========================================================================= */
// ! pcmfmts
// ? Shows all the supported audio codecs by the engine.
/* ========================================================================= */
{ "pcmfmts", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("FL").Header("EXT").Header("NAME", false)
      .Reserve(cPcmLibs->size());
// For each plugin
for(const PcmLib*const plPtr : *cPcmLibs)
{ // Get reference to class and write its data to the table
  const PcmLib &plRef = *plPtr;
  sTable.DataN(plRef.Serial()).DataE({
    { plRef.HaveDecoder(), 'L' }, { plRef.HaveEncoder(),  'S' }
  }).Data(plRef.GetExt()).Data(plRef.GetName());
} // Log total plugins
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cPcmLibs->size(), "format.", "formats."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'pcmfmts' function
/* ========================================================================= */
// ! pcms
// ? Shows all created 'Pcm' audio PCM data object classes created by LUA.
/* ========================================================================= */
{ "pcms", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Required pcm definition namespace
using namespace IPcmDef::P;
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("FLAG").Header("RATE")
      .Header("C").Header("BT").Header("B").Header("ALLOC")
      .Header("NAME", false).Reserve(cPcms->size());
// Walk through pcm classes
for(const Pcm*const pPtr : *cPcms)
{ // Get reference to class and write its data to the table
  const Pcm &pRef = *pPtr;
  sTable.DataN(pRef.Serial()).DataE({
    { pRef.PcmDataIsPurposeSample(),       'A' },
    { pRef.PcmDataIsDynamic(),             'Y' },
    { pRef.PcmDataIsNotDynamic(),          'y' },
    { pRef.FlagIsSet(PL_FCE_WAV),          'W' },
    { pRef.FlagIsSet(PL_FCE_CAF),          'C' },
    { pRef.FlagIsSet(PL_FCE_OGG),          'O' },
    { pRef.PcmDataIsBigEndian(),           'E' },
    { pRef.PcmDataIsSigned(),              'I' },
    { pRef.PcmDataIsActiveBigEndian(),     'b' },
    { pRef.PcmDataIsConvertBigEndian(),    'B' },
    { pRef.PcmDataIsActiveLittleEndian(),  'l' },
    { pRef.PcmDataIsConvertLittleEndian(), 'L' },
    { pRef.PcmDataIsActiveSigned(),        's' },
    { pRef.PcmDataIsConvertSigned(),       'S' },
    { pRef.PcmDataIsActiveSPUCompat(),     'z' },
    { pRef.PcmDataIsConvertSPUCompat(),    'Z' },
    { pRef.PcmDataIsActiveUnsigned(),      'u' },
    { pRef.PcmDataIsConvertUnsigned(),     'U' }
  }).DataN(pRef.PcmDataGetRate()).DataN(pRef.PcmDataGetChannels())
    .DataN(pRef.PcmDataGetBits()).DataN(pRef.PcmDataGetBytes())
    .DataN(pRef.PcmDataGetAlloc()).Data(pRef.NameGet());
} // Log texture counts
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cPcms->size(), "pcm.", "pcms."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'pcms' function
/* ========================================================================= */
// ! quit
// ? Performs an 'lend' command and then asks the engine and process to
// ? terminate after sandbox destruction.
/* ========================================================================= */
{ "quit", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Quit the engine and inform user of the result
cConsole->ConsoleAddLine(cLua->LuaTryEventOrForce(EMC_QUIT) ?
  "Bypassing guest end routine and terminating engine!" :
  "Asking guest to end execution and terminating engine.");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'quit' function
/* ========================================================================= */
// ! restart
// ? Performs an 'lend' command and then asks the engine and process to
// ? restart after sandbox destruction. If you specify an argument
// ? (any argument) then the process is restarted WITHOUT the original
// ? command-line arguments.
/* ========================================================================= */
{ "restart", 1, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Restart the process and inform user of the result
cConsole->ConsoleAddLine(aArgs.size() == 2 ?
  (cLua->LuaTryEventOrForce(EMC_QUIT_RESTARTNP) ?
    "Bypassing guest end routine and restarting engine with no args!" :
    "Asking guest to end execution and restarting engine with no args.") :
  (cLua->LuaTryEventOrForce(EMC_QUIT_RESTART) ?
    "Bypassing guest end routine and restarting engine!" :
    "Asking guest to end execution and restarting engine."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'restart' function
/* ========================================================================= */
// ! samples
// ? Shows all created 'Sample' sound effect object classes created by LUA.
/* ========================================================================= */
{ "samples", 1, 1, CFL_AUDIO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Make a table to automatically format our data neatly
Statistic sTable;
sTable.Header("ID").Header("LBI").Header("RBI").Header("PFMT").Header("SFMT")
      .Header("NAME", false).Reserve(cSamples->size());
// Walk sample object list
for(const Sample*const sPtr : *cSamples)
{ // Get reference to class and write its data to the table
  const Sample &sRef = *sPtr;
  sTable.DataN(sRef.Serial()).DataN(sRef.SampleLeftName())
        .DataN(sRef.SampleNameCount() >= 2 ? sRef.SampleRightName() : 0)
        .DataH(sRef.SampleGetFormat(),4).DataH(sRef.SampleGetSFormat(),4)
        .Data(sRef.NameGet());
} // Number of items in buffer
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cSamples->size(), "sample.", "samples."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'samples' function
/* ========================================================================= */
// ! shaders
// ? Shows all created OpenGL 'Shader' object classes internally used by the
// ? engine. These are provided for reference only and never change, nor can be
// ? interacted with by LUA.
/* ========================================================================= */
{ "shaders", 1, 2, CFL_VIDEO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Make a table to automatically format our data neatly
Statistic sTable;
sTable.Header("ID").Header("PID").Header("L").Header("C").Header("SID")
      .Header("TYPE").Header("CODE").Header("NAME", false)
      .Reserve(cShaders->size() * 3);
// Shader count
size_t stShaders = 0;
// Walk shader list
for(const Shader*const sPtr : *cShaders)
{ // Get reference to class
  const Shader &sRef = *sPtr;
  // Store shader information
  sTable.DataN(sRef.Serial()).DataN(sRef.GetProgramId())
        .Data(StrFromBoolYN(sRef.IsLinked())).DataN(sRef.size())
        .Data().Data().Data().Data();
  // For each shader item, add data for each shader
  for(const ShaderCell &scRef : sRef)
    sTable.Data().Data().Data().Data().DataN(scRef.GetHandle())
          .DataH(scRef.GetType()).DataN(scRef.GetCodeLength())
          .Data(scRef.NameGet());
  // Increment number of shaders
  stShaders = stShaders + sRef.size();
} // Print output and number of shaders listed
cConsole->ConsoleAddLineF("$$ and $.", sTable.Finish(),
  StrPluraliseNum(cShaders->size(), "program", "programs"),
  StrPluraliseNum(stShaders, "shader", "shaders"));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'shaders' function
/* ========================================================================= */
// ! shot
// ? Takes a screenshot and saves it to disk.
/* ========================================================================= */
{ "shot", 1, 1, CFL_VIDEO, [](const Args &){
/* ------------------------------------------------------------------------- */
LuaUtilClassCreate<SShot>(cLua->LuaGetState(), cSShots)->DumpMain();
// Although SShot is asynchronous, theres no way to clean up the stack so
// we'll just delete it straight away.
LuaBaseRemove(cLua->LuaGetState(), 1);
/* ------------------------------------------------------------------------- */
} },                                   // End of 'shot' function
/* ========================================================================= */
// ! sockets
// ? Shows all created network 'Socket' object classes created by LUA.
/* ========================================================================= */
{ "sockets", 1, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Id specified?
if(aArgs.size() == 2)
{ // Parse the specified id
  const unsigned uId = StrToNum<unsigned>(aArgs[1]);
  // For each socket. Try to find the FD specified and return the class
  // if we can't find, tell the console we could not find it.
  const SocketsItConst sicIt{ SocketFind(uId) };
  if(sicIt == cSockets->cend())
    return cConsole->ConsoleAddLine(
      "The specified socket id was not matched.");
  // Get reference to socket
  const Socket &sRef = **sicIt;
  // Get socket flags
  const SocketFlagsConst sfcFlags{ sRef.FlagGet() };
  // Tokens for status
  const StdStringView ssvStatus
      ((sfcFlags.FlagIsSet(SS_CLOSEDBYCLIENT)) ? "ClientClosed"
    : ((sfcFlags.FlagIsSet(SS_CLOSEDBYSERVER)) ? "ServerClosed"
    : ((sfcFlags.FlagIsSet(SS_STANDBY))        ? "Disconnected"
    : ((sfcFlags.FlagIsSet(SS_DISCONNECTING))  ? "Disconnecting"
    : ((sfcFlags.FlagIsSet(SS_UPGRADED))       ? "WebSocketConnected"
    : ((sfcFlags.FlagIsSet(SS_DOWNLOADING))    ? "Downloading"
    : ((sfcFlags.FlagIsSet(SS_REPLYWAIT))      ? "ReplyWait"
    : ((sfcFlags.FlagIsSet(SS_SENDREQUEST))    ? "SendRequest"
    : ((sfcFlags.FlagIsSet(SS_CONNECTED))      ? "Connected"
    : ((sfcFlags.FlagIsSet(SS_CONNECTING))     ? "Connecting"
    : ((sfcFlags.FlagIsSet(SS_INITIALISING))   ? "Initialising"
    : cCommon->CommonUnknown())))))))))));
  // Initial connection status
  const StdString strOutput{
    StrFormat("Status for socket $<$>...\n"
      "- Status: $; Flags: 0x$$; Error: $$; Descriptor: $ (0x$$).\n"
      "- Address: $; Port: $$; IP: $."
      "$"
      "$",
      uId, sRef.NameGet(),
      ssvStatus, StdIOSHex, sfcFlags.FlagGet(), StdIOSDec, sRef.GetError(),
        sRef.GetFD(), StdIOSHex, sRef.GetFD(),
      sRef.SocketGetAddress(), StdIOSDec, sRef.SocketGetPort(),
        sRef.SocketGetIPAddress(),
      sRef.FlagIsSet(SS_VHOST) ?
        StrFormat("\n- Real host: $.", sRef.SocketGetRealHost()) :
        cCommon->CommonBlankStr(),
      sRef.SocketIsSecure() ?
        StrFormat("\n- Encryption: $.",
          StrIsBlank(sRef.GetCipher(), cCommon->CommonUnresolved())) :
        cCommon->CommonBlankStr()) };
  // If the socket is not connected?
  if(sfcFlags.FlagIsClear(SS_CONNECTED))
    return cConsole->ConsoleAddLine(strOutput);
   // Use disconnect time or connect time
  const double dConnect = sfcFlags.FlagIsSet(SS_STANDBY) ?
    ClockTimePointRangeToClampedDouble(sRef.SocketGetTDisconnected(),
      sRef.SocketGetTConnected()) :
    cmHiRes.ClockTimePointToClampedDouble(sRef.SocketGetTConnected()),
  // Set connected to connection time
  dInitial = ClockTimePointRangeToClampedDouble(sRef.SocketGetTConnected(),
    sRef.SocketGetTConnect()),
  // Get last read and write time
  dRead = cmHiRes.ClockTimePointToClampedDouble(sRef.SocketGetTRead()),
  dWrite = cmHiRes.ClockTimePointToClampedDouble(sRef.SocketGetTWrite());
  // Write connected information
  return cConsole->ConsoleAddLineF("$\n"
    "- RX Queue: $; Packets: $; Bytes: $ ($); Last: $ ago.\n"
    "- TX Queue: $; Packets: $; Bytes: $ ($); Last: $ ago.\n"
    "- Connected: $; Initial: $; Latency: $.",
    strOutput,
    sRef.SocketGetRXQCount(), sRef.SocketGetRXpkt(), sRef.SocketGetRX(),
      StrToBytes(sRef.SocketGetRX()), TimeToShortDuration(dRead),
    sRef.SocketGetTXQCount(), sRef.SocketGetTXpkt(), sRef.SocketGetTX(),
      StrToBytes(sRef.SocketGetTX()), TimeToShortDuration(dWrite),
      TimeToShortDuration(dConnect), TimeToShortDuration(dInitial),
      TimeToShortDuration(UtilMaximum(dRead - dWrite, dWrite - dRead)));
} // Make neatly formatted table
Statistic sTable;
sTable.Header("#").Header("FLAG").Header("IP").Header("PORT")
      .Header("ADDRESS", false).Header("IDENTIFIER", false)
      .Reserve(cSockets->size());
// Walk through sockets
for(const Socket*const sPtr : *cSockets)
{ // Get reference to class and socket flags
  const Socket &sRef = *sPtr;
  const SocketFlagsConst sfcFlags{ sRef.FlagGet() };
  // Show status
  sTable.DataN(sRef.Serial()).DataE({
    { sfcFlags.FlagIsSet(SS_INITIALISING),   'I' },
    { sfcFlags.FlagIsSet(SS_ENCRYPTION),     'X' },
    { sfcFlags.FlagIsSet(SS_CONNECTING),     'T' },
    { sfcFlags.FlagIsSet(SS_CONNECTED),      'O' },
    { sfcFlags.FlagIsSet(SS_SENDREQUEST),    'H' },
    { sfcFlags.FlagIsSet(SS_REPLYWAIT),      'R' },
    { sfcFlags.FlagIsSet(SS_DOWNLOADING),    'D' },
    { sfcFlags.FlagIsSet(SS_UPGRADED),       'U' },
    { sfcFlags.FlagIsSet(SS_DISCONNECTING),  'N' },
    { sfcFlags.FlagIsSet(SS_STANDBY),        'B' },
    { sRef.GetError() != 0,                  'E' },
    { sfcFlags.FlagIsSet(SS_CLOSEDBYSERVER), 'S' },
    { sfcFlags.FlagIsSet(SS_CLOSEDBYCLIENT), 'C' }
  }).Data(sRef.SocketGetIPAddress()).DataN(sRef.SocketGetPort())
    .Data(sRef.SocketGetAddress()).Data(sRef.NameGet());
} // Show result
cConsole->ConsoleAddLineF("$$ ($ connected).\n"
  "Total RX Packets: $; Bytes: $ ($).\n"
  "Total TX Packets: $; Bytes: $ ($).",
  sTable.Finish(), StrPluraliseNum(cSockets->size(), "socket", "sockets"),
  cSockets->astConnected.load(),
  cSockets->aullRXp.load(), cSockets->aullRX.load(),
    StrToBytes(cSockets->aullRX.load()),
  cSockets->aullTXp.load(), cSockets->aullTX.load(),
    StrToBytes(cSockets->aullTX.load()));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'sockets' function
/* ========================================================================= */
// ! sockreset
// ? Tries to forcefully close all currently open socket connections.
/* ========================================================================= */
{ "sockreset", 2, 2, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Get parameter and if user requested to close all connections? Close all
// the sockets and report how many we closed and return
const StdString &strId = aArgs[1];
if(strId == "*")
  return cConsole->ConsoleAddLineA(StrPluraliseNum(SocketReset(),
    "connection", "connections"), " closed.");
// Parse the specified id. Try to find the FD specified and return the class
const unsigned uId = StrToNum<unsigned>(strId);
const SocketsItConst sicIt{ SocketFind(uId) };
// Report if socket was not matched, or the result of disconnection.
if(sicIt == cSockets->cend())
  cConsole->ConsoleAddLine("The specified socket id was not matched!");
else cConsole->ConsoleAddLineF("Connection $ $ closed.",
  uId, ((*sicIt)->SocketSendDisconnect() ? "has been" : "is already"));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'sockreset' function
/* ========================================================================= */
// ! sources
// ? Shows all created audio 'Source' object classes created by LUA.
/* ========================================================================= */
{ "sources", 1, 2, CFL_AUDIO, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Get reference to sources collector class and lock it so it's not changed
const LockGuard lgSourcesSync{ cSources->MutexGet() };
// If we have more than one parameter?
if(aArgs.size() == 2)
{ // Get slot data and return if it is a bad slot
  const size_t stId = StrToNum<size_t>(aArgs[1]);
  if(stId >= cSources->size())
    return cConsole->ConsoleAddLine("Invalid source id!");
  const Source &soRef =
    **StdNext(cSources->cbegin(), static_cast<ssize_t>(stId));
  // Log texture counts
  return cConsole->ConsoleAddLineF("Source $ (#$) detail...\n"
    "- Position: $, $, $.\n"           "- Velocity: $, $, $.\n"
    "- Direction: $, $, $.\n"          "- Rolloff distance: $.\n"
    "- Reference distance: $.\n"       "- Maximum distance: $.\n"
    "- Gain: $.\n"                     "- Minimum gain: $.\n"
    "- Maximum gain: $.\n"             "- Pitch: $.",
    soRef.Serial(), stId, soRef.SourceGetPositionX(),
    soRef.SourceGetPositionY(), soRef.SourceGetPositionZ(),
    soRef.SourceGetVelocityX(), soRef.SourceGetVelocityY(),
    soRef.SourceGetVelocityZ(), soRef.SourceGetDirectionX(),
    soRef.SourceGetDirectionY(), soRef.SourceGetDirectionZ(),
    soRef.SourceGetRollOff(), soRef.SourceGetRefDist(),
    soRef.SourceGetMaxDist(), soRef.SourceGetGain(), soRef.SourceGetMinGain(),
    soRef.SourceGetMaxGain(), soRef.SourceGetPitch());
} // Text table class to help us write neat output
Statistic sTable;
sTable.Header("#").Header("ID").Header("SID").Header("FLAG").Header("BQ")
      .Header("BP").Header("BI").Header("GAIN").Header("PITCH")
      .Header("TIME").Header("SAMPLE").Header("BYTE")
      .Reserve(cSources->size());
// Id number
size_t stId = 0;
// Walk through sources
for(const Source*const soPtr : *cSources)
{ // Get reference to class
  const Source &soRef = *soPtr;
  // Get source play state and type
  const ALenum alState = soRef.SourceGetState();
  const ALuint uType = soRef.SourceGetType();
  // Add data to text table
  sTable.DataN(stId++).DataN(soRef.Serial()).DataN(soRef.SourceGet())
        .DataE({{ soRef.SourceIsClass(),     'C' },
                { soRef.LockIsSet(),         'L' },
                { soRef.SourceGetLooping(),  'O' },
                { soRef.SourceGetRelative(), 'R' },
                { soRef.SourceGetExternal(), 'X' },
                { true, alState == AL_INITIAL ? 'I' :
                       (alState == AL_PLAYING ? 'P' :
                       (alState == AL_PAUSED  ? 'H' :
                       (alState == AL_STOPPED ? 'S' : '?'))) },
                { true, uType == AL_UNDETERMINED ? 'U' :
                       (uType == AL_STATIC       ? 'T' :
                       (uType == AL_STREAMING    ? 'R' : '?')) }})
        .DataN(soRef.SourceGetBuffersQueued())
        .DataN(soRef.SourceGetBuffersProcessed())
        .DataN(soRef.SourceGetBuffer())
        .DataN(soRef.SourceGetGain(),6)
        .DataN(soRef.SourceGetPitch(),6)
        .DataN(soRef.SourceGetElapsed(),6)
        .DataN(soRef.SourceGetSample())
        .DataN(soRef.SourceGetByte());
} // Show total
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cSources->size(), "source.", "sources."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'sources' function
/* ========================================================================= */
// ! sqlcheck
// ? Checks the SQLite database to see if it is structured properly.
/* ========================================================================= */
{ "sqlcheck", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Don't continue if theres a transaction in progress
if(cSql->SqlActive())
  return cConsole->ConsoleAddLine("Sql transaction already active!");
// Compact the database and print the reason if failed
cConsole->ConsoleAddLine(cSql->SqlCheckIntegrity() ?
  "UDB check has passed!" : cSql->SqlGetErrorStr());
// Reset sql transaction because it will leave arrays registered
cSql->SqlReset();
/* ------------------------------------------------------------------------- */
} },                                   // End of 'sqlcheck' function
/* ========================================================================= */
// ! sqlvac
// ? Completely compacts and defragments (vacuum) the SQLite database reducing
// ? it's size on disk. Note that if a conservative hard memory limit is set,
// ? this is prone to out of memory failures so make sure the hard limit is
// ? large enough.
/* ========================================================================= */
{ "sqlvac", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Don't continue if theres a transaction in progress
if(cSql->SqlActive())
  return cConsole->ConsoleAddLine("Sql transaction already active!");
// Get current size
const uint64_t ullBefore = cSql->SqlSize();
// Do the defrag and say why if failed
if(cSql->SqlOptimise())
  return cConsole->ConsoleAddLineF("UDB vacuum failed with $<$> because $.",
    cSql->SqlGetErrorAsIdString(), cSql->SqlGetError(),
    cSql->SqlGetErrorStr());
// Get elapsed time (don't move this, or ->SqlReset() clears the duration).
const double dT = cSql->SqlTime();
// Clear up result as it allocates arrays
cSql->SqlReset();
// Get new size in bytes
const uint64_t ullAfter = cSql->SqlSize();
// Set changed bytes
const int64_t llChange = static_cast<int64_t>(ullAfter - ullBefore);
// Get change percentile
const double dPC = -100.0 + UtilMakePercentage(ullAfter, ullBefore);
// Write summary
cConsole->ConsoleAddLine(llChange ?
  // If udb did change?
  StrFormat("UDB changed $B ($; $$$%) to $B ($) from $B ($) in $.",
    llChange, StrToBytes(-llChange,0), StdIOSSetPrecision(2), StdIOSFixed, dPC,
    ullAfter, StrToBytes(ullAfter, 0), ullBefore, StrToBytes(ullBefore, 0),
    durShort.Parse(dT)) :
  // Udb did not change so show the result
  StrFormat("UDB unchanged at $B ($) in $.",
    ullAfter, StrToBytes(ullAfter, 0), durShort.Parse(dT)));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'sqldefrag' function
/* ========================================================================= */
// ! sqlend
// ? Ends the currently 'in-progress' SQL transaction. Used only if for some
// ? reason SQL is stuck in one.
/* ========================================================================= */
{ "sqlend", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Don't continue if theres a transaction in progress
if(cSql->SqlNotActive())
  return cConsole->ConsoleAddLine("Sql transaction not active!");
// End transaction
cConsole->ConsoleAddLineF("Sql transaction$ ended.",
  cSql->SqlEnd() == SQLITE_OK ? cCommon->CommonBlankStr() : " NOT");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'sqlend' function
/* ========================================================================= */
// ! sqlexec
// ? Performs the desired SQL query on the SQLite database. Theres is
// ? absolutely zero restriction to using this so use it at your own risk.
/* ========================================================================= */
{ "sqlexec", 2, 0, CFL_BASIC, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Don't continue if theres a transaction in progress
if(cSql->SqlActive())
  return cConsole->ConsoleAddLine("Sql transaction already active!");
// Execute the string and catch exceptions
if(cSql->SqlExecuteAndSuccess(StrImplode(aArgs, cCommon->CommonSpace(), 1)))
{ // Get records and if we did not have any?
  const SqlResult &srRef = cSql->SqlGetRecords();
  if(srRef.empty())
  { // If we should show the rows affected. This is sloppy but sqllite
    // doesn't support resetting sqlite3_changes result yet :(
    const StdString &strFirst = StrToLowCaseRef(UtilToNonConst(aArgs[1]));
    // Show rows affected if we have them
    if(strFirst == "insert" || strFirst == "update" || strFirst == "delete")
      cConsole->ConsoleAddLineF("$ affected in $.",
        StrPluraliseNum(cSql->SqlAffected(), "record", "records"),
          cSql->SqlTimeStr());
    // Show time
    else if(cSql->SqlTime() > 0)
      cConsole->ConsoleAddLineF("Query time was $.", cSql->SqlTimeStr());
  } // Results were returned?
  else
  { // Data for output
    Statistic sTable;
    sTable.Header("R#").Header("C#").Header("SIZE").Header("KEY", false)
          .Header("T").Header("VALUE", false)
          .Reserve(srRef.size() * srRef.front().size());
    // Record id
    size_t stRecordId = 0;
    // For each record, print the column and value of each record.
    for(const SqlRecordsMap &srmRef : srRef)
    { // Column id
      size_t stColumnId = 0;
      // For each column in the record
      for(const SqlRecordsMapPair &srmpRef : srmRef)
      { // Get reference to the record data
        const SqlData &sdRef = srmpRef.second;
        // Add row, column id, size and key name
        sTable.DataN(stRecordId).DataN(stColumnId++)
              .DataN(sdRef.MemSize()).Data(srmpRef.first);
        // What type is it?
        switch(sdRef.iType)
        { // 64-bit integer?
          case SQLITE_INTEGER:
          { // Get integer
            const sqlite3_int64 llVal = sdRef.MemReadInt<sqlite3_int64>();
            // StrFormat and store in spreadsheet
            sTable.Data("I").DataF("$ (0x$$)", llVal, StdIOSHex, llVal);
            // Done
            break;
          } // 64-bit IEEE float?
          case SQLITE_FLOAT:
            sTable.Data("F").DataN(sdRef.MemReadInt<double>()); break;
          // Raw data? Just write number of bytes
          case SQLITE_BLOB:
            sTable.Data("B").Data("<Blob>"); break;
          // Text?
          case SQLITE_TEXT:
            sTable.Data("T").Data(sdRef.MemToStringSafe()); break;
          // No data
          case SQLITE_NULL:
            sTable.Data("N").Data(cCommon->CommonNull()); break;
          // Unknown type (impossible)
          default:
            sTable.Data("?")
              .DataF("<Type $[0x$$]>", sdRef.iType, StdIOSHex, sdRef.iType);
              break;
        }
      } // Increase record number
      stRecordId++;
    } // Show number of records matched and rows affected
    cConsole->ConsoleAddLineA(sTable.Finish(), StrFormat("$ matched in $.",
      StrPluraliseNum(stRecordId, "record", "records"), cSql->SqlTimeStr()));
  }
} // Error occured?
else cConsole->ConsoleAddLineF("Query took $ with $<$>: $!",
  cSql->SqlTimeStr(), cSql->SqlGetErrorAsIdString(), cSql->SqlGetError(),
  cSql->SqlGetErrorStr());
// Reset sql transaction because it will leave arrays registered
cSql->SqlReset();
/* ------------------------------------------------------------------------- */
} },                                   // End of 'sqlexec' function
/* ========================================================================= */
// ! sqls
// ? Lists all the databases created.
/* ========================================================================= */
{ "sqls", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID", false).Header("FLAG").Header("CH").Header("CM")
      .Header("CS").Header("P").Header("CU").Header("CUS").Header("CW")
      .Header("DF").Header("LH").Header("LMF").Header("LMS").Header("LU")
      .Header("P").Header("ScU").Header("StU").Header("TBS").Header("AFF")
      .Header("ERR").Header("ROW").Header("ID", false).Reserve(cSqls->size());
// Walk through Sql classes
for(const Sql*const sPtr : *cSqls)
{ // Get reference to class and if the database is opened?
  const Sql &sRef = *sPtr;
  // Put initial data and flags in the output
  sTable.DataN(sRef.Serial()).DataE({
    { sPtr->SqlActive(),                 'A' },
    { sPtr->FlagIsSet(SF_DELETEEMPTYDB), 'D' },
    { sPtr->SqlIsError(),                'E' },
    { sPtr->LockIsSet(),                 'L' },
    { sPtr->SqlIsOpened(),               'O' },
    { sPtr->FlagIsSet(SF_ISTEMPDB),      'T' },
  });
  // If the database is opened?
  if(sRef.SqlIsOpened())
  { // Get usage information (db has to be open to call these)
    const SqlIntPair sipLU{ cSql->SqlGetLookasideUsed() },
      sipCU{ cSql->SqlGetCacheUsed() }, sipScU{ cSql->SqlGetSchemaUsed() },
      sipStU{ cSql->SqlGetStmtUsed() }, sipLH{ cSql->SqlGetLookasideHit() },
      sipLMS{ cSql->SqlGetLookasideMissSize() },
      sipLMF{ cSql->SqlGetLookasideMissFull() },
      sipCH{ cSql->SqlGetCacheHit() }, sipCM{ cSql->SqlGetCacheMiss() },
      sipCW{ cSql->SqlGetCacheWrite() }, sipDF{ cSql->SqlGetDeferredFks() },
      sipCUS{ cSql->SqlGetCacheUsedShared() },
      sipCS{ cSql->SqlGetCacheSpill() }, sipTBS{ cSql->SqlGetTempBufSpill() };
      // Put active data in output
      sTable.DataN(sipCH.first)        .DataN(sipCM.first)
            .DataN(sipCS.first)        .DataN(sipCS.second)
            .DataN(sipCU.first)        .DataN(sipCUS.first)
            .DataN(sipCW.first)        .DataN(sipDF.first)
            .DataN(sipLH.second)       .DataN(sipLMF.second)
            .DataN(sipLMS.second)      .DataN(sipLU.first)
            .DataN(sipLU.second)       .DataN(sipScU.first)
            .DataN(sipStU.first)       .DataN(sipTBS.first)
            .DataN(sPtr->SqlAffected());
  } // Put all opened data in a row
  else sTable.Data().Data().Data().Data().Data().Data().Data().Data()
             .Data().Data().Data().Data().Data().Data().Data().Data()
             .Data();
  // Put rest of data in table
  sTable.DataN(sPtr->SqlGetError())
        .DataN(sPtr->SqlGetRecords().size())
        .Data(sPtr->NameGet());
} // Log counts
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cSqls->size(), "database.", "databases."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'sqls' function
/* ========================================================================= */
// ! stats
// ? Lists currently loaded stat objects.
/* ------------------------------------------------------------------------- */
{ "stats", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID", false).Header("HEADERS").Header("CELLS").Header("ROWS")
  .Reserve(cStats->size());
// Walk through Stat classes
for(const Stat*const sPtr : *cStats)
{ // Get reference to class and write its data to the table
  const Stat &sRef = *sPtr;
  sTable.DataN(sRef.Serial()).DataN(sRef.Headers()).DataN(sRef.Cells())
        .DataN(sRef.Rows());
} // Log counts
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cStats->size(), "stat.", "stats."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'bins' function
/* ========================================================================= */
// ! stopall
// ? Attempts to stop all currently playing 'Sample' and 'Stream' object
// ? classes.
/* ========================================================================= */
{ "stopall", 1, 1, CFL_AUDIO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Tell audio to stop all sounds from playing
cAudio->AudioStopAll();
// Log event count
cConsole->ConsoleAddLine("Stopping all sounds from playing.");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'stopall' function
/* ========================================================================= */
// ! streams
// ? Shows all created audio 'Stream' object classes created by LUA.
/* ========================================================================= */
{ "streams", 1, 1, CFL_AUDIO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Synchronise the streams collector list
const LockGuard lgStreamsSync{ cStreams->MutexGet() };
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("FLAG").Header("LOOP").Header("LENGTH")
      .Header("TIME").Header().Header("SAMPLE").Header().Header("VOL")
      .Header("C").Header("RATE").Header("TYPE").Header("BRU")
      .Header("BRN").Header("BRL").Header("BRW").Header("NAME", false)
      .Reserve(cStreams->size());
// Walk through sources
for(Stream*const sPtr : *cStreams)
{ // Get reference to class and write its data to the table
  Stream &sRef = *sPtr;
  sTable.DataN(sRef.Serial()).DataE({
    { sRef.LuaRefIsSet(),     'E' }, { sRef.LockIsSet(),   'L' },
    { sRef.StreamIsPlaying(), 'P' }
  }).Data(sRef.StreamGetLoop() == -1 ?
       "INF" : StrFromNum(sRef.StreamGetLoop()))
    .DataN(sRef.StreamGetOggBytes()).DataN(sRef.StreamGetElapsedSafe(), 1)
    .DataN(sRef.StreamGetDurationSafe(), 1).DataN(sRef.StreamGetPositionSafe())
    .DataN(sRef.StreamGetSamplesSafe()).DataN(sRef.StreamGetVolume(), 2)
    .DataN(sRef.StreamGetChannels()).DataN(sRef.StreamGetRate())
    .Data(sRef.StreamGetFormatName()).DataN(sRef.StreamGetBitRateUpper())
    .DataN(sRef.StreamGetBitRateNominal()).DataN(sRef.StreamGetBitRateLower())
    .DataN(sRef.StreamGetBitRateWindow()).Data(sRef.NameGet());
} // Show stream classes count
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cStreams->size(), "stream.", "streams."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'streams' function
/* ========================================================================= */
// ! system
// ? Displays the currently detected operating system.
/* ========================================================================= */
{ "system", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Print OS stats
cConsole->ConsoleAddLineF("$-bit $ version $.$ build $ locale $.",
  cSystem->OSBits(), cSystem->OSName(), cSystem->OSMajor(), cSystem->OSMinor(),
  cSystem->OSBuild(), cSystem->OSLocale());
/* ------------------------------------------------------------------------- */
} },                                   // End of 'system' function
/* ========================================================================= */
// ! textures
// ? Shows all created OpenGL 'Texture' object classes created by LUA including
// ? classes internally used by the engine.
/* ========================================================================= */
{ "textures", 1, 2, CFL_VIDEO, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Number of built-in Texture and Font classes we have.
const size_t stBuiltIns = 2;
// If we have more than one parameter?
if(aArgs.size() == 2)
{ // Get texture id and return if it is a bad slot
  const size_t stFontStart = stBuiltIns,
               stTexStart = stFontStart + cFonts->size(),
               stTexEnd = stTexStart + cTextures->size(),
               stId = StrToNum<size_t>(aArgs[1]);
  if(stId >= stTexEnd)
    return cConsole->ConsoleAddLine("Invalid id!");
  // Pick correct texture. Complecated but we keep the engine loaded textures
  // hidden on purpose.
  const Texture &tRef =
       stId == 0 ? cConGfx->ConGfxGetTextureRef()
    : (stId == 1 ? cConGfx->ConGfxGetFontRef()
    : (stId < stTexStart ?
      **StdNext(cFonts->cbegin(),
        static_cast<ssize_t>(stId - stFontStart))
    : **StdNext(cTextures->cbegin(),
        static_cast<ssize_t>(stId - stTexStart))));
  // Prepare output
  Statistic sTable;
  sTable.Header("ID").Header("TID").Header("W").Header("H").Header("T1V1X")
        .Header("T1V1Y").Header("T1V2X").Header("T1V2Y").Header("T1V3X")
        .Header("T1V3Y").Header("T2V1X").Header("T2V1Y").Header("T2V2X")
        .Header("T2V2Y").Header("T2V3X").Header("T2V3Y");
  // Enumerate each coordinate list (texture)
  size_t stIndex = 0, stTotal = 0;
  for(const Texture::CoordList &tclList : tRef.clTiles)
  { // Enumerate each coordinate data in the list
    size_t stTIndex = 0;
    for(const Texture::CoordData &tcdData : tclList)
    { // Show ids and dimensions
      sTable.DataN(stIndex).DataN(stTIndex++).DataN(tcdData.DimGetWidth())
            .DataN(tcdData.DimGetHeight());
      // Enumerate each triangle data and print each texcoord value
      using namespace IFboItem::P;
      for(const FboItem::TriTexData &ttdData : tcdData)
        for(const GLfloat fV : ttdData)
          sTable.DataN(fV, 3);
    } // Increment list/texture index
    ++stIndex;
    // Add to total tiles
    stTotal += tclList.size();
  } // Show command summary
  return cConsole->ConsoleAddLineF("$$ and $ ($ bytes) in '$'.",
    sTable.Finish(), StrPluraliseNum(stTotal, "tile", "tiles"),
    StrPluraliseNum(stIndex, "texture", "textures"),
    stTotal * sizeof(Texture::CoordData), tRef.NameGet());
} // Populate texture information spreadsheet
const function ShowTextureInfo{
  [](Statistic &sTable, const size_t stIndex, const Texture &tRef)
{ // Add data to table
  sTable.DataN(stIndex).DataN(tRef.Serial())
        .DataE({{ tRef.LockIsSet(),           'L' },
                { tRef.FlagIsSet(TF_DELETE),  'D' },
                { tRef.FlagIsSet(IP_FONT),    'F' },
                { tRef.FlagIsSet(IP_TEXTURE), 'T' }})
        .DataN(tRef.TextureGetSubCount()).DataN(tRef.TextureGetMipmaps())
        .DataN(tRef.TextureGetFilter()).DataN(tRef.TextureTileGetCount())
        .DataN(tRef.TextureTileGetWidth()).DataN(tRef.TextureTileGetHeight())
        .DataN(tRef.TextureGetPaddingWidth(), 0)
        .DataN(tRef.TextureGetPaddingHeight(), 0).Data(tRef.NameGet());
} };
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("#").Header("ID").Header("FLAG").Header("SC").Header("MM")
      .Header("TF").Header("TLT").Header("TSSX").Header("TSSY").Header("TSPX")
      .Header("TSPY").Header("IDENTIFIER", false)
      .Reserve(stBuiltIns + cFonts->size() + cTextures->size());
// Include console texture and font
size_t stIndex = 0;
ShowTextureInfo(sTable, stIndex++, cConGfx->ConGfxGetTextureRef());
ShowTextureInfo(sTable, stIndex++, cConGfx->ConGfxGetFontRef());
// Walk through font textures and textures classes
for(const Font*const fPtr : *cFonts)
  ShowTextureInfo(sTable, stIndex++, *fPtr);
for(const Texture*const tPtr : *cTextures)
  ShowTextureInfo(sTable, stIndex++, *tPtr);
// Log texture counts (+ 2 for the console texture and font)
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(stIndex, "texture.", "textures."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'textures' function
/* ========================================================================= */
// ! threads
// ? Shows all created 'Thread' object classes created by the engine. These
// ? threads are not controllable by the guest and are here for reference only.
/* ========================================================================= */
{ "threads", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Get reference to threads collector class and lock it so it's not changed
const LockGuard lgThreadsSync{ cThreads->MutexGet() };
// Make a table to automatically format our data neatly
Statistic sTable;
sTable.Header("ID").Header("FLAG").Header("P").Header("STTIME")
      .Header("ENTIME").Header("UPTIME").Header("IDENTIFIER", false)
      .Reserve(cThreads->size());
// For each thread pointer
for(const Thread*const tPtr : *cThreads)
{ // Get reference to class and write its data to the table
  const Thread &tRef = *tPtr;
  sTable.DataN(tRef.Serial()).DataE({
    { tRef.ThreadIsStandBy(),   'S' }, { tRef.ThreadHaveCallback(),   'C' },
    { tRef.ThreadIsParamSet(),  'P' }, { tRef.ThreadIsInitialising(), 'I' },
    { tRef.ThreadIsRunning(),   'R' }, { tRef.ThreadShouldExit(),     'A' },
    { tRef.ThreadIsJoinable(),  'J' }, { tRef.ThreadIsExitRetry(),    'Y' },
    { tRef.ThreadIsExitOk(),    'O' }, { tRef.ThreadIsExitError(),    'E' },
    { tRef.ThreadIsExitExc(),   'X' }, { tRef.ThreadIsExited(),       'F' },
  }).DataN(tRef.ThreadGetPerf())
    .Data(TimeToShortDuration(cLog->
      CCDeltaToClampedDouble(tRef.ThreadGetStartTime())))
    .Data(TimeToShortDuration(cLog->
      CCDeltaToClampedDouble(tRef.ThreadGetEndTime())))
    .Data(TimeToShortDuration(tRef.ThreadIsRunning()
       ? cmHiRes.ClockTimePointToClampedDouble(tRef.ThreadGetStartTime())
       : ClockTimePointRangeToClampedDouble(tRef.ThreadGetEndTime(),
           tRef.ThreadGetStartTime())))
    .Data(tRef.NameGet());
} // Show number of threads
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cThreads->size(), "thread (", "threads ("),
  ThreadGetRunning(), " running).");
/* ------------------------------------------------------------------------- */
} },                                   // End of 'threads' function
/* ========================================================================= */
// ! time
// ? Displays the current local and UTC time (if different).
/* ========================================================================= */
{ "time", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Timestamp to use
const char*const cpFmt = "%a %b %d %H:%M:%S %Y %z";
// Get current time
const StdTimeT tTime = cmSys.ClockGetTimeSeconds();
// Check if timezone's are different, if they are the same? Show local time
if(TimeLocalTTtoStr(tTime, "%z") == TimeUTCTTtoStr(tTime, "%z"))
  cConsole->ConsoleAddLineF("Local and universal time is $.",
    TimeUTCTTtoStr(tTime, cpFmt));
// Write current local and universal system time
else cConsole->ConsoleAddLineF("Local time is $.\nUniversal time is $.",
  TimeLocalTTtoStr(tTime, cpFmt), TimeUTCTTtoStr(tTime, cpFmt));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'time' function
/* ========================================================================= */
// ! version
// ? Shows the current engine version.
/* ========================================================================= */
{ "version", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
cConsole->PrintVersion();
/* ------------------------------------------------------------------------- */
} },                                   // End of 'version' function
/* ========================================================================= */
// ! urls
// ? Shows the current url object count.
/* ========================================================================= */
{ "urls", 1, 1, CFL_BASIC, [](const Args &){
/* ------------------------------------------------------------------------- */
// Log event counts
cConsole->ConsoleAddLine(StrPluraliseNum(cUrls->size(),
  "url class.", "url classes."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'events' function
/* ========================================================================= */
// ! videos
// ? Shows all created motion 'Video' object classes created by LUA.
/* ========================================================================= */
{ "videos", 1, 1, CFL_AUDIOVIDEO, [](const Args &){
/* ------------------------------------------------------------------------- */
// Get reference to videos collector class and lock it so it's not changed
const LockGuard lgVideosSync{ cVideos->MutexGet() };
// Text table class to help us write neat output
Statistic sTable;
sTable.Header("ID").Header("FLAG").Header("PCMF").Header("P").Header("C")
      .Header("FRMW").Header("FRMH").Header("PICW").Header("PICH")
      .Header("OX").Header("OY").Header("FPS").Header("TIME").Header("FD")
      .Header("FR").Header("FL").Header("AVD").Header("LEN")
      .Header("NAME", false).Reserve(cVideos->size());
// Walk through textures classes
for(const Video*const vPtr : *cVideos)
{ // Get reference to class and write its data to the table
  const Video &vRef = *vPtr;
  sTable.DataN(vRef.Serial())
    .DataE({
      { vRef.VideoGet709(),            '7' },
      { vRef.VideoIsSourceAvailable(), 'A' },
      { vRef.FlagIsSet(FL_FILTER),     'F' },
      { vRef.VideoGetKeyed(),          'K' },
      { vRef.LuaRefIsSet(),            'L' },
      { vRef.FlagIsSet(FL_PLAY),       'P' },
      { vRef.VideoGetFDR(),            'R' },
      { vRef.FlagIsSet(FL_STOP),       'S' },
      { vRef.FlagIsSet(FL_THEORA),     'T' },
      { vRef.FlagIsSet(FL_VORBIS),     'V' },
    })
    .Data(vRef.VideoGetFormatAsIdentifier())
    .DataH(vRef.VideoGetPixelFormat(),4).DataN(vRef.VideoGetColourSpace())
    .DataN(vRef.VideoGetFrameWidth()).DataN(vRef.VideoGetFrameHeight())
    .DataN(vRef.VideoGetWidth()).DataN(vRef.VideoGetHeight())
    .DataN(vRef.VideoGetOriginX()).DataN(vRef.VideoGetOriginY())
    .DataN(vRef.VideoGetFPS(), 2).DataN(vRef.VideoGetTime(), 3)
    .DataN(vRef.VideoGetFrame()).DataN(vRef.VideoGetFrames())
    .DataN(vRef.VideoGetFramesSkipped()).DataN(vRef.VideoGetDrift(), 2)
    .DataN(vRef.VideoGetLength()).Data(vRef.NameGet());
} // Log counts
cConsole->ConsoleAddLineA(sTable.Finish(),
  StrPluraliseNum(cVideos->size(), "video.", "videos."));
/* ------------------------------------------------------------------------- */
} },                                   // End of 'videos' function
/* ========================================================================= */
// ! vmlist
// ? Shows all the supported desktop resolutions supported by the currently
// ? selected monitor. You can specify an alternative monitor ID number to see
// ? which desktop resolutions ar suported by that monitor. Use 'mlist' to see
// ? the currently detected monitor list.
/* ========================================================================= */
{ "vmlist", 1, 2, CFL_VIDEO, [](const Args &aArgs){
/* ------------------------------------------------------------------------- */
// Monitor number and return if invalid
const size_t stMonitorSelected =
  aArgs.size() == 1 ? 0 : StrToNum<size_t>(aArgs[1]);
if(stMonitorSelected >= cDisplay->MonitorsCount())
  return cConsole->ConsoleAddLineF("Invalid monitor $ specified!",
    stMonitorSelected);
// Header (to be printed twice)
Statistic sTable;
sTable.Header("VM").Header("A").Header("HORI").Header("VERT").Header("CD")
      .Header("HTZ").Header("RD").Header("GD").Header("BD")
      .Header("ASR ", false);
// Get selected monitor and add extra headers if more than one mode
const GlFWMonitor &gfwmRef = cDisplay->MonitorsGet(stMonitorSelected);
if(gfwmRef.Count() > 1)
  sTable.DupeHeader().Reserve(cDisplay->MonitorsCount() / 2);
else sTable.Reserve(1);
// Enumerate each resolution
StdForEach(seq, gfwmRef.Begin(), gfwmRef.End(),
  [&sTable, &gfwmRef](const GlFWRes &gfwrRef)
{ // Write each resolution to the table
  sTable.DataN(gfwrRef.Index())
        .Data(StrFromBoolYN(&gfwrRef == gfwmRef.PrimaryPtr()))
        .DataN(gfwrRef.Width()).DataN(gfwrRef.Height()).DataN(gfwrRef.Depth())
        .DataN(gfwrRef.Refresh()).DataN(gfwrRef.Red()).DataN(gfwrRef.Green())
        .DataN(gfwrRef.Blue())
        .Data(StrFromRatio(gfwrRef.Width(), gfwrRef.Height()));
}); // Print number of video modes
cConsole->ConsoleAddLineF("$$ supported on monitor #$ ($).", sTable.Finish(),
  StrPluraliseNum(gfwmRef.Count(), "mode", "modes"), stMonitorSelected,
  gfwmRef.Name());
/* ------------------------------------------------------------------------- */
} },                                   // End of 'vmlist' function
/* ========================================================================= */
// ! vreset
// ? Completely shuts down the rendering portion the engine and reinitialises
// ? it. There could be a short delay as textures are rebuilt and re-uploaded
// ? to the OpenGL driver by the engine and the guest author (if used).
/* ========================================================================= */
{ "vreset", 1, 1, CFL_VIDEO, [](const Args &){
/* ------------------------------------------------------------------------- */
cEvtMain->EvtMainRequestQuitThread();
/* ------------------------------------------------------------------------- */
} },                                   // End of 'vreset' function
/* ========================================================================= */
// ! wreset
// ? Resets the window position and size to the specified values set by
// ? the currently set 'win_width', 'win_height', 'win_posx' and 'win_posy'
// ? cvars.
/* ========================================================================= */
{ "wreset", 1, 1, CFL_VIDEO, [](const Args &){
/* ------------------------------------------------------------------------- */
cDisplay->DisplayRequestReposition();
/* ------------------------------------------------------------------------- */
} },                                   // End of 'wreset' function
/* ------------------------------------------------------------------------- */
}},                                    // End of array
/* == EoF =========================================================== EoF == */
