/* == SQL.HPP ============================================================== **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This module handles writing and reading of persistant data to a     ## **
** ## database on disk.                                                   ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace ISql {                       // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace IAsset::P;             using namespace IClock::P;
using namespace ICmdLine::P;           using namespace ICommon::P;
using namespace ICollector::P;         using namespace ICrypt::P;
using namespace ICVarDef::P;           using namespace IDir::P;
using namespace IDuration::P;          using namespace IError::P;
using namespace IFlags::P;             using namespace IFrame::P;
using namespace IGCHelper::P;          using namespace IInterval::P;
using namespace ILog::P;               using namespace ILookupArray::P;
using namespace ILuaBase::P;           using namespace ILuaIdent::P;
using namespace ILuaLib::P;            using namespace ILuaUtil::P;
using namespace IPSplit::P;            using namespace IMemory::P;
using namespace IName::P;              using namespace ISerial::P;
using namespace IStd::P;               using namespace IString::P;
using namespace ISystem::P;            using namespace ISysUtil::P;
using namespace IUtil::P;              using namespace LSql;
/* -- Replacement for SQLITE_TRANSIENT which cases warnings ---------------- */
static const sqlite3_destructor_type fcbSqliteTransient =
  reinterpret_cast<sqlite3_destructor_type>(-1);
/* -- Single argument execution concept (SqlDoExecuteParam()) -------------- */
template<typename AnyType>             // Is a const char pointer?
  constexpr static bool StdIsConstCharPtr = StdIsSame<AnyType, const char*>;
template<typename AnyType>             // Is a 'Memory' or 'MemConst' class?
  constexpr static bool StdIsMemoryClass =
    StdIsSame<AnyType, MemConst> || StdIsSame<AnyType, Memory>;
template<typename AnyType,                                     // Any type
         typename DecayedType = StdRemoveConstVolRef<AnyType>> // Omit &const
concept SqlIsValidSingleArgExec =
  StdIsIntegral<DecayedType> ||        // Is an integer?...
  StdIsFloat<DecayedType> ||           // ...or is a float?
  StdIsString<DecayedType> ||          // ...or is an std::string(_view)?
  StdIsMemoryClass<DecayedType>;       // ...or is a 'Memoery/MemConst' class?
/* -- Double argument execution concept (SqlDoExecuteParam()) -------------- */
template<typename AnyType1, typename AnyType2>
  constexpr static bool StdIsCharInt =
    StdIsConstCharPtr<AnyType1> &&     // Type 1 is const char*?
    StdIsIntegral<AnyType2>;           // ...and type 2 is integral?
template<typename AnyType1, typename AnyType2>
  constexpr static bool StdIsIntChar =
    StdIsIntegral<AnyType1> &&         // Type 1 is integral?
    StdIsConstCharPtr<AnyType2>;       // ...and type 2 is const char*?
template<typename AnyType1,                                      // Any type 1
         typename AnyType2,                                      // Any type 2
         typename DecayedType1 = StdRemoveConstVolRef<AnyType1>, // Omit &const
         typename DecayedType2 = StdRemoveConstVolRef<AnyType2>> // Omit &const
concept SqlIsValidDoubleArgExec =
  StdIsCharInt<DecayedType1, DecayedType2> ||  // const char* / integer?
  StdIsIntChar<DecayedType1, DecayedType2>;    // integer / const char*?
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* -- Public typedefs ------------------------------------------------------ */
BUILD_FLAGS(unsigned, SqlCVarData,     // Sql cvar data types
  /* -- (Note: Don't ever change these around) ----------------------------- */
  SD_NONE        {SqlCVarDataFlag[0]}, // No flags for this cvar in db?
  SD_ENCRYPTED   {SqlCVarDataFlag[1]}  // The data value was encrypted?
);/* ----------------------------------------------------------------------- */
BUILD_FLAGS(unsigned, Sql,             // Sql flags classes
  /* ----------------------------------------------------------------------- */
  SF_NONE                {SqlFlag[0]}, // No settings?
  SF_ISTEMPDB            {SqlFlag[1]}, // Is temporary database?
  SF_DELETEEMPTYDB       {SqlFlag[2]}  // Delete empty databases?
);/* ----------------------------------------------------------------------- */
enum ADResult : unsigned               // Results for CanDeleteDatabase()
{ /* ----------------------------------------------------------------------- */
  ADR_OK_NO_TABLES,                    // [0] No tables exist (delete ok)
  ADR_OK_NO_RECORDS,                   // [1] No records exist (delete ok)
  /* ----------------------------------------------------------------------- */
  ADR_ERR,                             // [2] Min error value (delete denied)
  /* ----------------------------------------------------------------------- */
  ADR_ERR_TEMP_DB = ADR_ERR,           // [2] Is temporary database?
  ADR_ERR_DENY_OPTION,                 // [3] Delete not allowed by guest?
  ADR_ERR_LU_TABLE,                    // [4] Error looking up table?
  ADR_ERR_TABLES_EXIST,                // [5] Tables exist?
  ADR_ERR_LU_RECORD,                   // [6] Error looking up records?
  ADR_ERR_RECORDS_EXIST,               // [7] Records exist?
  /* ----------------------------------------------------------------------- */
  ADR_MAX                              // [8] Maximum number of result types
};/* ----------------------------------------------------------------------- */
CTOR_BEGIN(Sqls, Sql, CLHelperUnsafe,  // Sql collector class
  /* -- Const strings ------------------------------------------------------ */
  using ADRList   = LookupArray<ADR_MAX>;       // AD result strings list
  using ErrorList = LookupArray<SQLITE_NOTICE>; // SQLite errors strings list
  /* ----------------------------------------------------------------------- */
  SqlFlags         sFlags;             // Sql flags
  const ErrorList  elStrings;          // SQLite error strings list
  const ADRList    adrlStrings;        // Can db be deleted strings list
  const StdString  strMemoryDBName;    // Memory only database (no disk)
  const StdString  strCVKeyColumn;     // Name of cvar 'key' column
  const StdString  strCVFlagsColumn;   // Name of cvar 'flags' column
  const StdString  strCVValueColumn;   // Name of cvar 'value' column
  const StdStringView ssvCVTable;      // Name of cvar table
  const StdStringView ssvLCTable;      // Name of lua cache table
  const StdStringView ssvLCCRCColumn;  // Name of lua cache 'crc' column
  const StdStringView ssvLCTimeColumn; // Name of lua cache 'time' column
  const StdStringView ssvLCRefColumn;  // Name of lua cache 'ref' column
  const StdStringView ssvLCCodeColumn; // Name of lua cache 'data' column
  const StdStringView ssvOn;           // "ON" strings
  const StdStringView ssvOff;          // "OFF" strings
  const StdStringView ssvPKeyTable;    // Name of pvt key table
  const StdStringView ssvPIndexColumn; // Name of pvt key 'index' column
  const StdStringView ssvPValueColumn; // Name of pvt key 'value' column
  const StdStringView ssvSKeyTable;    // Name of schema table
  const StdStringView ssvSIndexColumn; // Name of schema 'index' column
  const StdStringView ssvSValueColumn; // Name of schema 'value' column
  const StdStringView ssvSVersionKey;  // Name of schema version record name
  int              iLookasideCount;    // Number of buffers to preallocate
  int              iLookasideSize;     // Length of each buffer
  size_t           stLookaside;        // Preallocation size for lookaside
  unsigned         uQueryRetries;      // Times to retry query before failing
  ClkDuration      cdRetry;            // Sleep for this time when retrying
);/* ----------------------------------------------------------------------- */
static Sql *cSql = nullptr;            // Pointer to main SQL db (Core::Sql)
/* ------------------------------------------------------------------------- */
struct SqlData :                       // Query response data item class
  /* -- Base classes ------------------------------------------------------- */
  public Memory                        // Memory block and type
{ /* -- Sql type variable -------------------------------------------------- */
  int              iType;              // Type of memory in block
  /* -- Move assignment operator ------------------------------------------- */
  SqlData &operator=(SqlData &&sdOther)
    { MemSwap(sdOther); iType = sdOther.iType; return *this; }
  /* -- Initialise with rvalue memory and type ----------------------------- */
  SqlData(Memory &&mRef,               // Memory to record data
          const int iNType) :          // Type of the contents in record data
    /* -- Initialisers ----------------------------------------------------- */
    Memory{ StdMove(mRef) },           // Move other memory block other
    iType(iNType)                      // Copy other type over
    /* -- No code ---------------------------------------------------------- */
    {}
  /* -- Move constructor --------------------------------------------------- */
  SqlData(SqlData &&sdOther) :
    /* -- Initialisers ----------------------------------------------------- */
    SqlData{ StdMove(sdOther), sdOther.iType }
    /* -- No code ---------------------------------------------------------- */
    {}
};/* ----------------------------------------------------------------------- */
MAPPACK_BUILD(SqlRecords, const StdString, SqlData);
using SqlResult = StdList<SqlRecordsMap>; // vector of key/raw data blocks
using SqlIntPair = StdPair<sqlite3_int64,sqlite3_int64>; // SQLite integer pair
/* ------------------------------------------------------------------------- */
enum PurgeResult : unsigned            // Result to a purge request
{ /* ----------------------------------------------------------------------- */
  PR_FAIL,                             // [0] Sql call failed with error
  PR_OK,                               // [1] Sql call succeeded with changes
  PR_OK_NC,                            // [2] Sql call succeeded but no changes
};/* ----------------------------------------------------------------------- */
enum CreateTableResult : unsigned      // Create table result
{ /* ----------------------------------------------------------------------- */
  CTR_FAIL,                            // [0] Sql create table failed
  CTR_OK,                              // [1] Sql call commited the variable
  CTR_OK_ALREADY,                      // [2] Sql table already doesn't exist
};/* ----------------------------------------------------------------------- */
CTOR_MEM_BEGIN_CSLAVE(Sqls, Sql, ICHelperUnsafe),
  /* -- Base classes ------------------------------------------------------- */
  public SqlFlags                      // Flags for this database
{ /* -- Schema version ----------------------------------------------------- */
  constexpr static const sqlite3_int64 llVersion = 1; // Expected schema ver
  /* -- Variables ---------------------------------------------------------- */
  sqlite3         *sqlDB;              // Pointer to SQL context
  int              iError;             // Last error code
  SqlResult        srKeys;             // Last execute data result
  ClkDuration      cdQuery;            // Last query execution time
  /* -- Convert sql error id to string ---------------------------- */ private:
  const StdStringView &SqlResultToString(const int iCode) const
    { return ctParent.elStrings.LukArrayGet(iCode); }
  /* -- Convert ADR id to string ------------------------------------------- */
  const StdStringView &SqlADResultToString(const ADResult adrResult) const
    { return ctParent.adrlStrings.LukArrayGet(adrResult); }
  /* -- Build a new node into the a records list --------------------------- */
  void SqlDoPair(SqlRecordsMap &srmMap, const int iType,
    const char*const cpKey, const void*const vpPtr, const size_t stSize)
  { // Generate the memory block with the specified data.
    Memory mData{ stSize, vpPtr };
    // Generate the pair value and move the memory into it.
    SqlData sdRef{ StdMove(mData), iType };
    // Insert a new pair moving key and value across.
    srmMap.emplace(make_pair(cpKey, StdMove(sdRef)));
  }
  /* -- Build a new node from an integral or float value ------------------- */
  template<typename IntType>
    requires StdIsIntegral<IntType> || StdIsFloat<IntType>
  void SqlDoPairInt(SqlRecordsMap &srmMap, const int iType,
    const char*const cpKey, const IntType itVal)
  { SqlDoPair(srmMap, iType, cpKey, &itVal, sizeof(itVal)); }
  /* -- Set error code ----------------------------------------------------- */
  void SqlSetError(const int iCode = SQLITE_OK) { iError = iCode; }
  /* -- Compile the sql command and store output rows ---------------------- */
  void SqlDoStep(sqlite3_stmt*const stmtData)
  { // Retry count
    unsigned uRetries = 0;
    // Until we're done with all the data
    for(SqlSetError(sqlite3_step(stmtData));
        SqlIsErrorNotEqual(SQLITE_DONE);
        SqlSetError(sqlite3_step(stmtData)))
    { // Check status
      switch(SqlGetError())
      { // Success so continue execution normal or error in the row
        case SQLITE_OK: case SQLITE_ROW: break;
        // The database is busy?
        case SQLITE_BUSY:
          // Wait a little and try again if busy until we've retried enough
          if(++uRetries < ctParent.uQueryRetries ||
             ctParent.uQueryRetries == StdMaxUInt)
            { StdSuspend(ctParent.cdRetry); continue; }
          // Return failure
          [[fallthrough]];
        // Complete and utter failure
        default: return;
      } // Create key/memblock map and reserve entries
      SqlRecordsMap srmMap;
      // For each column, add to string/memblock map
      const int iColMax = sqlite3_column_count(stmtData);
      for(int iCol = 0; iCol < iColMax; ++iCol)
      { // What's the column type? Also save the value, we need it
        switch(const int iType = sqlite3_column_type(stmtData, iCol))
        { // 64-bit integer? Size the memory block and assign integer to it
          case SQLITE_INTEGER:
          { // Insert the int64 data into the vector
            SqlDoPairInt(srmMap, iType, sqlite3_column_name(stmtData, iCol),
              sqlite3_column_int64(stmtData, iCol));
            break;
          } // 64-bit IEEE float?
          case SQLITE_FLOAT:
          { // Insert the double into the vector
            SqlDoPairInt(srmMap, iType, sqlite3_column_name(stmtData, iCol),
              sqlite3_column_double(stmtData, iCol));
            break;
          } // Raw data?
          case SQLITE_BLOB:
          { // Copy blob to a memory block if there's something to copy
            SqlDoPair(srmMap, iType, sqlite3_column_name(stmtData, iCol),
              sqlite3_column_blob(stmtData, iCol),
              static_cast<size_t>(sqlite3_column_bytes(stmtData, iCol)));
            break;
          } // Text?
          case SQLITE_TEXT:
          { // Copy to a memory block if there is something to copy
            SqlDoPair(srmMap, iType, sqlite3_column_name(stmtData, iCol),
              sqlite3_column_text(stmtData, iCol),
              static_cast<size_t>(sqlite3_column_bytes(stmtData, iCol)));
            break;
          } // NULL?
          case SQLITE_NULL:
          { // Copy to a memory block if there is something to copy
            SqlDoPair(srmMap, iType, sqlite3_column_name(stmtData, iCol),
              nullptr, 0);
            break;
          } // Unknown data type (shouldn't ever get here?)
          default:
          { // Warn on invalid type
            cLog->LogWarningExSafe("Sql ignored unknown result type $[0x$$$] "
              "for column '$' sized $ bytes.", iType, StdIOSHex, iType,
              StdIOSDec, sqlite3_column_name(stmtData, iCol),
              sqlite3_column_bytes(stmtData, iCol));
            break;
          }
        }
      } // Move key/values into records list if there were keys inserted
      if(!srmMap.empty()) srKeys.emplace_back(StdMove(srmMap));
    } // Set error code to OK because it's set to SQLITE_DONE
    SqlSetError();
  }
  /* -- Sends arguments to sql if at maximum ------------------------------- */
  bool SqlDoExecuteParamCheckCommit(sqlite3_stmt*const stmtData, int &iCol,
    const int iMax)
  { // Don't do anything if there is an error
    if(SqlIsError()) return false;
    // If we're not at the maximum parameters yet? Ok to continue
    if(iCol < iMax) { ++iCol; return true; }
    // Do step and tell caller to stop if failed
    SqlDoStep(stmtData);
    if(SqlIsError()) return false;
    // Reset bindings so we can insert another
    SqlSetError(sqlite3_reset(stmtData));
    if(SqlIsError()) return false;
    // Reset column id
    iCol = 0;
    // Success
    return true;
  }
  /* -- Sends arguments to sql if at maximum and process next -------------- */
  template<typename ...VarArgs>
    void SqlDoExecuteParamCheckCommitNext(sqlite3_stmt*const stmtData,
      int &iCol, const int iMax, VarArgs &&...vaArgs)
  { // Check the commit and process the next argument if we can carry on
    if(SqlDoExecuteParamCheckCommit(stmtData, iCol, iMax))
      SqlDoExecuteParam(iCol, iMax, stmtData, StdForward<VarArgs>(vaArgs)...);
  }
  /* -- No more calls so just compile what we have left -------------------- */
  void SqlDoExecuteParam(const int iCol, const int iMax,
    sqlite3_stmt*const stmtData)
  { // Return if there are no columns currently queued
    if(!iCol) return;
    // I forgot to specify all the parameters properly
    XC("Internal error: Not enough Sql parameters sent!",
      "Statement", sqlite3_sql(stmtData), "Expected", iMax, "Actual", iCol);
  }
  /* -- Process a single argument  integer --------------------------------- */
  template<typename AnyType, typename ...VarArgs>
    requires SqlIsValidSingleArgExec<AnyType>
  void SqlDoExecuteParam(int &iCol, const int iMax,
      sqlite3_stmt*const stmtData, AnyType &&atVal, VarArgs &&...vaArgs)
  { // Get decayed type without reference or const
    using DecayedType = StdRemoveConstVolRef<AnyType>;
    // Is a memory block?
    if constexpr(StdIsMemoryClass<DecayedType>)
    { // Log the parameter
      cLog->LogNLCDebugExSafe("- Arg #$<Mem/Blob> = $ bytes.",
        iCol, atVal.template MemSize<int>());
      // Process as blob then pass next arguments
      SqlSetError(sqlite3_bind_blob(stmtData, iCol,
        atVal.template MemPtr<char>(), atVal.template MemSize<int>(),
        fcbSqliteTransient));
    } // Is a STL string or string view?
    else if constexpr(StdIsString<DecayedType>)
    { // Is a STL string?
      if constexpr(StdIsStdString<DecayedType>)
        cLog->LogDebugExSafe("- Arg #$<Str/Text> = \"$\" ($ bytes).",
          iCol, atVal, atVal.size());
      // Is a STL string view?
      else if constexpr(StdIsStdStringView<DecayedType>)
        cLog->LogDebugExSafe("- Arg #$<StrV/Text> = \"$\" ($ bytes).",
          iCol, atVal, atVal.size());
      // Unhandled types
      else static_assert(false, "Unknown STL string type!");
      // Process as text then pass next arguments
      SqlSetError(sqlite3_bind_text(stmtData, iCol, atVal.data(),
        UtilIntOrMax<int>(atVal.size()), fcbSqliteTransient));
    } // Is an integer?
    else if constexpr(StdIsIntegral<DecayedType>)
    { // Log 64-bit int types
      if constexpr(StdIsSame<DecayedType, int64_t>)
        cLog->LogDebugExSafe("- Arg #$<Int64/Int> = $ <$0x$>.",
          iCol, atVal, StdIOSHex, atVal);
      // Log int types
      else if constexpr(StdIsSame<DecayedType, int>)
        cLog->LogDebugExSafe("- Arg #$<Int/Int> = $ <$0x$>.",
          iCol, atVal, StdIOSHex, atVal);
      // Log unsigned int types
      else if constexpr(StdIsSame<DecayedType, unsigned>)
        cLog->LogDebugExSafe("- Arg #$<UInt/Int> = $ <$0x$>.",
          iCol, atVal, StdIOSHex, atVal);
      // Log long types
      else if constexpr(StdIsSame<DecayedType, long>)
        cLog->LogDebugExSafe("- Arg #$<Long/Int> = $ <$0x$>.",
          iCol, atVal, StdIOSHex, atVal);
      // Log short types
      else if constexpr(StdIsSame<DecayedType, short>)
        cLog->LogDebugExSafe("- Arg #$<Short/Int> = $ <$0x$>.",
          iCol, atVal, StdIOSHex, atVal);
      // Unhandled types
      else static_assert(false, "Unknown integral type!");
      // Process as integer then pass next arguments
      SqlSetError(sqlite3_bind_int64(stmtData, iCol,
        static_cast<sqlite_int64>(atVal)));
    } // Is floating point number?
    else if(StdIsFloat<DecayedType>)
    { // Log the double parameter?
      if constexpr(StdIsSame<DecayedType, double>)
        cLog->LogDebugExSafe("- Arg #$<Double/Num> = $$.",
          iCol, StdIOSFixed, atVal);
      // Log the float parameter?
      else if constexpr(StdIsSame<DecayedType, float>)
        cLog->LogDebugExSafe("- Arg #$<Float/Num> = $$.",
          iCol, StdIOSFixed, atVal);
      // Unhandled types (impossible?)
      else static_assert(false, "Unknown float type!");
      // Log the unknown precision?
      // Process as integer then pass next arguments
      SqlSetError(sqlite3_bind_double(stmtData, iCol,
        static_cast<double>(atVal)));
    } // Unhandled types (impossible?)
    else static_assert(false, "Unknown float or integral type!");
    // Check the commit and process the next argument
    SqlDoExecuteParamCheckCommitNext(stmtData, iCol, iMax,
      StdForward<VarArgs>(vaArgs)...);
  }
  /* -- Initialise as a c-string with the specified size as text ----------- */
  template<typename AnyType1, typename AnyType2, typename ...VarArgs>
    requires SqlIsValidDoubleArgExec<AnyType1, AnyType2>
  void SqlDoExecuteParam(int &iCol, const int iMax,
    sqlite3_stmt*const stmtData, AnyType1 &&atOne, AnyType2 &&atTwo,
    VarArgs &&...vaArgs)
  { // Get decayed type without reference or const
    using DecayedType1 = StdRemoveConstVolRef<AnyType1>;
    using DecayedType2 = StdRemoveConstVolRef<AnyType2>;
    // Is text? (const size_t, const char*)
    if constexpr(StdIsIntChar<DecayedType1, DecayedType2>)
    { // Log the parameter
      cLog->LogDebugExSafe("- Arg #$<Size+CStr/Text> = \"$\" ($ bytes).",
        iCol, atTwo, atOne);
      // Process as text then pass next arguments
      SqlSetError(sqlite3_bind_text(stmtData, iCol, atTwo,
        UtilIntOrMax<int>(atOne), fcbSqliteTransient));
    } // Is blob? (const char*, const size_t)
    else if constexpr(StdIsCharInt<DecayedType1, DecayedType2>)
    { // Log the parameter
      cLog->LogNLCDebugExSafe("- Arg #$<Ptr+Size/Blob> = $ bytes.",
        iCol, atTwo);
      // Process as blob then pass next arguments
      SqlSetError(sqlite3_bind_blob(stmtData, iCol, atOne,
        UtilIntOrMax<int>(atTwo), fcbSqliteTransient));
    } // Unhandled types
    else static_assert(false, "Unknown double type!");
    // Check the commit and process the next argument
    SqlDoExecuteParamCheckCommitNext(stmtData, iCol, iMax,
      StdForward<VarArgs>(vaArgs)...);
  }
  /* -- Send command to sql in raw format ---------------------------------- */
  template<typename ...VarArgs>
    void SqlDoExecute(const StdStringView &strvQuery, VarArgs &&...vaArgs)
  { // Reset previous results
    SqlReset();
    // Set query start time
    const Interval ivStart;
    // Statement preparation
    sqlite3_stmt *stmtData = nullptr;
    SqlSetError(sqlite3_prepare_v2(sqlDB, strvQuery.data(),
      UtilIntOrMax<int>(strvQuery.size()), &stmtData, nullptr));
    // If succeeded then start parsing the input and ouput
    if(SqlIsNoError())
    { // Free the statement context incase of exception
      using SqliteStatementPtr = StdUniquePtr<sqlite3_stmt,
        function<decltype(sqlite3_finalize)>>;
      const SqliteStatementPtr sspPtr{ stmtData, sqlite3_finalize };
      // Get number of parameters required to bind and if there is any
      if(const int iMax = sqlite3_bind_parameter_count(stmtData))
      { // Column id
        int iCol = 1;
        // Get maximum parameters allowed before we have to send them
        SqlDoExecuteParam(iCol, iMax, stmtData,
          StdForward<VarArgs>(vaArgs)...);
      } // We don't have parameters so just execute the statement
      else SqlDoStep(stmtData);
    } // Get end query time to get total execution duration
    cdQuery = ivStart.CIDelta();
  }
  /* -- Get database usage information ------------------------------------- */
  SqlIntPair SqlGetUsage(const int iOp) const
  { // Get the requested value and return the result
#if defined(LINUX)
    // Ubuntu 26.04 LTS built in sqlite doesn't support *64 variant yet.
    int iCurrent, iPeak;
    const int iResult =
      sqlite3_db_status(sqlDB, iOp, &iCurrent, &iPeak, 0);
    return iResult == SQLITE_OK ?
      SqlIntPair{ static_cast<sqlite3_int64>(iCurrent),
                  static_cast<sqlite3_int64>(iPeak) } :
      SqlIntPair{ -1LL, static_cast<sqlite3_int64>(iResult) };
#else
    // We build our own sqlite so the *64 variant function does work.
    sqlite3_int64 llCurrent, llPeak;
    const int iResult =
      sqlite3_db_status64(sqlDB, iOp, &llCurrent, &llPeak, 0);
    return iResult == SQLITE_OK ?
      SqlIntPair{ llCurrent, llPeak } :
      SqlIntPair{ -1LL, static_cast<sqlite3_int64>(iResult) };
#endif
  }
  /* -- Init database handle ----------------------------------------------- */
  sqlite3 *SqlInitHandle(const StdString &strFilename)
  { // Do the open and store the result code and return the handle
    sqlite3 *sqlDBout = nullptr;
    SqlSetError(sqlite3_open_v2(strFilename.data(), &sqlDBout,
      SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX |
      SQLITE_OPEN_SHAREDCACHE, reinterpret_cast<char*>(sqlDBout)));
    return sqlDBout;
  }
  /* -- Close the database without cleaning anything up -------------------- */
  void SqlDoDeInit()
  { // Ignore if no handle to deinit
    if(SqlIsNotOpened()) return;
    // Log deinitialisation
    cLog->LogDebugExSafe("Sql database '$' deinitialising...", NameGet());
    // Finalise statements and if we found orphans
    if(const size_t stOrphans = SqlFinalise())
      cLog->LogWarningExSafe("Sql finalised $ orphan statements.", stOrphans);
    // Function to close the database
    auto SqlDoClose = [this]()
    { // Log that we're closing the database
      cLog->LogDebugExSafe("Sql database '$' closing...", NameGet());
      // Number of retries needed to close the database
      unsigned uRetries;
      // Wait until the database can be closed
      for(uRetries = 0; sqlite3_close(sqlDB) == SQLITE_BUSY; ++uRetries)
      { // Keep trying to clean up if we can (this shouldn't really happen).
        SqlFinalise();
        // Don't whore the CPU usage while waiting for async ops.
        StdSuspend();
      } // Say we closed the database
      cLog->LogExSafe(uRetries > 0 ? LH_WARNING : LH_INFO,
        "Sql database '$' closed with $ retries.",
        NameGet(), uRetries);
    }; // Function to check if the database can be deleted
    auto SqlCanDatabaseBeDeleted = [this]()->ADResult
    { // No if this is a temporary database as theres nothing to delete.
      if(FlagIsSet(SF_ISTEMPDB)) return ADR_ERR_TEMP_DB;
      // No if we are not allowed to delete the database
      if(FlagIsClear(SF_DELETEEMPTYDB)) return ADR_ERR_DENY_OPTION;
      // Compare how many tables there are in the database...
      switch(SqlGetRecordCount("sqlite_master",
        " AS tables WHERE `type`='table'"))
      { // Error occured? Don't delete the database!
        case StdMaxSizeT: return ADR_ERR_LU_TABLE;
        // No tables? Delete the database!
        case 0: return ADR_OK_NO_TABLES;
        // Only one or two tables (key and/or cvars table)?
        case 1: case 2:
          // Get number of records in the cvars table
          switch(SqlGetRecordCount(ctParent.ssvCVTable))
          { // Error occured? Don't delete the database!
            case StdMaxSizeT: return ADR_ERR_LU_RECORD;
            // Zero records? Delete the database! There is always the
            // mandatory private key inside the cvars database so there is no
            // point keeping that if there is nothing else in the cvars database.
            case 0: return ADR_OK_NO_RECORDS;
            // More than one record? Do not delete the database
            default: return ADR_ERR_RECORDS_EXIST;
          } // Call should not continue after this switch statement
        // More than one table? Do not delete
        default: return ADR_ERR_TABLES_EXIST;
      } // Call should not continue after this switch statement
    }; // Check if database should be deleted, if it should'nt?
    switch(const ADResult adrResult = SqlCanDatabaseBeDeleted())
    { // Deletion is ok?
      case ADR_OK_NO_TABLES:
      case ADR_OK_NO_RECORDS:
        // Print the result
        cLog->LogDebugExSafe("Sql will delete empty database because $ ($).",
          SqlADResultToString(adrResult), adrResult);
        // Close the database
        SqlDoClose();
        // Try to delete it and log the result
        if(!DirFileUnlink(NameGet()))
          cLog->LogWarningExSafe(
            "Sql empty database file '$' could not be deleted! $",
            NameGet(), StrFromErrNo());
        // Delete failure
        else cLog->LogDebugExSafe("Sql empty database file '$' deleted.",
          NameGet());
        // Done
        break;
      // Deletion is not ok?
      default:
        // Print the result
        cLog->LogDebugExSafe("Sql won't delete database because $ ($).",
          SqlADResultToString(adrResult), adrResult);
        // SQLite docs recommend us to optimise before closing.
        SqlPragma("optimize");
        // Close the database
        SqlDoClose();
        // Done
        break;
    } // Log deinitialisation
    cLog->LogDebugExSafe("Sql database '$' deinitialised.", NameGet());
  }
  /* -- Report the last query result --------------------------------------- */
  int SqlReportResult() const
  { // Log the result and the reason
    cLog->LogDebugExSafe("Sql execution took $ with $<$> and $.",
      SqlTimeStr(), SqlResultToString(SqlGetError()), SqlGetError(),
      SqlGetErrorStr());
    // Return error status
    return SqlGetError();
  }
  /* -- Set a pragma (used only with cvar callbacks) --------------- */ public:
  void SqlPragma(const StdStringView &ssvVar)
  { // Execute without value
    if(SqlExecute(StrAppend("PRAGMA ", ssvVar)))
    { // If it was not because the database is read only or busy? Throw error
      if(SqlIsNotBusyOrReadOnlyError())
        XC("Database reconfiguration error!",
          "Setting", ssvVar, "Error", SqlGetErrorStr(),
          "Code", SqlGetError());
      // Log error instead
      cLog->LogWarningExSafe(
        "Sql set pragma '$' failed because $ ($<$>)!",
        ssvVar, SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
    } // Log and return success
    else cLog->LogDebugExSafe("Sql pragma '$' succeeded.", ssvVar);
  }
  /* -- Set maximum size --------------------------------------------------- */
  bool SqlSetMaxSize(const uint64_t ullRequestedSize)
  { // Query the page size and if failed?
    const uint64_t ullPageSize = SqlGetPageSize(),
    // Calculate new requested maximum pages
    ullRequestedPages = UtilMaximum(1ULL, ullRequestedSize / ullPageSize),
    // Get current pages being used
    ullCurrentPages = SqlGetPages();
    // Return if we couldn't get the current number of used pages
    if(ullCurrentPages == StdMaxUInt64) return false;
    // Do set maximum size function
    auto DoSetMaxSize = [this, ullPageSize, ullCurrentPages]
      (const uint64_t ullActualPages)->bool {
      // Calculate real size divisible by page size
      const uint64_t ullActualSize = ullActualPages * ullPageSize;
      // SQLite will ignore the value we set if it is under this value
      cLog->LogDebugExSafe(
        "Sql setting maximum size to $ ($x$ pages)...",
        StrToBytes(ullActualSize), ullActualPages, StrToBytes(ullPageSize));
      // Set the new maximum size
      SqlPragma("max_page_count", StrFromNum(ullActualPages));
      if(SqlGetError() != SQLITE_OK) return false;
      // Get free pages and bytes
      const uint64_t ullFreePages = ullActualPages - ullCurrentPages,
                     ullFreeBytes = ullFreePages * ullPageSize;
      // Log number of pages available
      cLog->LogInfoExSafe(
        "Sql database has $ ($x$ pages) available.",
        StrToBytes(ullFreeBytes), ullFreePages, StrToBytes(ullPageSize));
      // Return success;
      return true;
    };// SQLite ignores the command if it is under the actual pages
    if(ullRequestedPages >= ullCurrentPages)
      return DoSetMaxSize(ullRequestedPages);
    // Calculate real size divisible by page size
    const uint64_t ullActualSize = ullRequestedPages * ullPageSize;
    // Warning to log to say that the value is invalid
    cLog->LogWarningExSafe(
      "Sql requested maximum size of $ ($x$ pages) is under the current "
      "database size and will frozen at the current size instead.",
      StrToBytes(ullActualSize), ullRequestedPages, StrToBytes(ullPageSize));
    // Set to the current size and return the result
    return DoSetMaxSize(ullCurrentPages);
  }
  /* -- Set a pragma (used only with cvar callbacks) ----------------------- */
  void SqlPragma(const StdStringView &ssvVar, const StdStringView &ssvVal)
  { // Execute with value
    if(SqlExecute(StrFormat("PRAGMA $=$", ssvVar, ssvVal)))
    { // If it was not because the database is read only or busy? Throw error
      if(SqlIsNotBusyOrReadOnlyError())
        XC("Database reconfiguration error!",
          "Variable", ssvVar,           "Value", ssvVal,
          "Error",    SqlGetErrorStr(), "Code",  SqlGetError());
      // Log and return failure
      cLog->LogWarningExSafe(
        "Sql set pragma '$' to '$' failed because $ ($<$>)!",
        ssvVar, ssvVal, SqlGetErrorStr(), SqlGetErrorAsIdString(),
        SqlGetError());
    } // Log and return success
    else cLog->LogDebugExSafe("Sql set pragma '$' to '$' succeeded.",
      ssvVar, ssvVal);
  }
  /* -- Is sqlite database opened? ----------------------------------------- */
  bool SqlIsNotOpened() const { return sqlDB == nullptr; }
  bool SqlIsOpened() const { return !SqlIsNotOpened(); }
  /* -- Get specific database usage information ---------------------------- */
  SqlIntPair SqlGetLookasideUsed() const
    { return SqlGetUsage(SQLITE_DBSTATUS_LOOKASIDE_USED); }
  SqlIntPair SqlGetCacheUsed() const
    { return SqlGetUsage(SQLITE_DBSTATUS_CACHE_USED); }
  SqlIntPair SqlGetSchemaUsed() const
    { return SqlGetUsage(SQLITE_DBSTATUS_SCHEMA_USED); }
  SqlIntPair SqlGetStmtUsed() const
    { return SqlGetUsage(SQLITE_DBSTATUS_STMT_USED); }
  SqlIntPair SqlGetLookasideHit() const
    { return SqlGetUsage(SQLITE_DBSTATUS_LOOKASIDE_HIT); }
  SqlIntPair SqlGetLookasideMissSize() const
    { return SqlGetUsage(SQLITE_DBSTATUS_LOOKASIDE_MISS_SIZE); }
  SqlIntPair SqlGetLookasideMissFull() const
    { return SqlGetUsage(SQLITE_DBSTATUS_LOOKASIDE_MISS_FULL); }
  SqlIntPair SqlGetCacheHit() const
    { return SqlGetUsage(SQLITE_DBSTATUS_CACHE_HIT); }
  SqlIntPair SqlGetCacheMiss() const
    { return SqlGetUsage(SQLITE_DBSTATUS_CACHE_MISS); }
  SqlIntPair SqlGetCacheWrite() const
    { return SqlGetUsage(SQLITE_DBSTATUS_CACHE_WRITE); }
  SqlIntPair SqlGetDeferredFks() const
    { return SqlGetUsage(SQLITE_DBSTATUS_DEFERRED_FKS); }
  SqlIntPair SqlGetCacheUsedShared() const
    { return SqlGetUsage(SQLITE_DBSTATUS_CACHE_USED_SHARED); }
  SqlIntPair SqlGetCacheSpill() const
    { return SqlGetUsage(SQLITE_DBSTATUS_CACHE_SPILL); }
  SqlIntPair SqlGetTempBufSpill() const
    { return SqlGetUsage(SQLITE_DBSTATUS_TEMPBUF_SPILL); }
  /* -- Execute a command from Lua ----------------------------------------- */
  int SqlExecuteFromLua(lua_State*const lS, const StdStringView &ssvQuery)
  { // Log progress
    cLog->LogDebugExSafe("Sql executing '$'<$> from LUA...",
      ssvQuery, ssvQuery.size());
    // Reset previous results
    SqlReset();
    // Set query start time
    const Interval ivStart;
    // Prepare the callers statement and if succeeded?
    sqlite3_stmt *stmtData = nullptr;
    SqlSetError(sqlite3_prepare_v2(sqlDB, ssvQuery.data(),
      UtilIntOrMax<int>(ssvQuery.size()), &stmtData, nullptr));
    if(SqlIsNoError())
    { // Free the statement context incase of exception
      using SqliteStatementPtr = StdUniquePtr<sqlite3_stmt,
        function<decltype(sqlite3_finalize)>>;
      const SqliteStatementPtr sspPtr{ stmtData, sqlite3_finalize };
      // Get maximum parameters allowed before we have to send them
      if(const int iMax = sqlite3_bind_parameter_count(stmtData))
      { // Starting LUA parameter and current enumerated parameter
        int iParam = 3;
        // No parameters specified? Just execute the statement
        if(LuaBaseIsNone(lS, iParam)) SqlSetError(SQLITE_FORMAT);
        // Parameter is valid?
        else
        { // Column id
          int iCol = 1;
          // Repeat...
          do
          { // Get lua variable type and compare its type
            switch(const int iType = LuaBaseType(lS, iParam))
            { // Variable is a number?
              case LUA_TNUMBER:
              { // Variable is actually an integer?
                if(LuaBaseIsInt(lS, iParam))
                { // Get integer, log it and add it as integer
                  const lua_Integer liInt = LuaBaseToInt(lS, iParam);
                  cLog->LogDebugExSafe("- Arg #$<Integer/Int> = $ <$0x$>.",
                    iCol, liInt, StdIOSHex, liInt);
                  SqlSetError(sqlite3_bind_int64(stmtData, iCol,
                    static_cast<sqlite_int64>(liInt)));
                } // Variable is actually a number
                else
                { // Get double, log it and add it as number
                  const lua_Number lnFloat = LuaBaseToNum(lS, iParam);
                  cLog->LogDebugExSafe("- Arg #$<Number/Float> = $$.",
                    iCol, StdIOSFixed, lnFloat);
                  SqlSetError(sqlite3_bind_double(stmtData, iCol,
                    static_cast<double>(lnFloat)));
                } // Done
                break;
              } // Variable is a string
              case LUA_TSTRING:
              { // Get string, store size, log parameter, add as string
                size_t stS;
                const char*const cpStr = LuaBaseToLStr(lS, iParam, stS);
                cLog->LogDebugExSafe(
                  "- Arg #$<String/Text> = \"$\" ($ bytes).",
                  iCol, cpStr, stS);
                SqlSetError(sqlite3_bind_text(stmtData,
                  iCol, cpStr, UtilIntOrMax<int>(stS), fcbSqliteTransient));
                break;
              } // Variable is a boolean
              case LUA_TBOOLEAN:
              { // Get boolean, log parameter, convert and add as integer
                const bool bBool = LuaBaseToBool(lS, iParam);
                cLog->LogDebugExSafe("- Arg #$<Bool/Int> = $.",
                  iCol, StrFromBoolTF(bBool));
                SqlSetError(sqlite3_bind_int64(stmtData, iCol,
                  static_cast<sqlite_int64>(bBool)));
                break;
              } // Variable is a 'nil'
              case LUA_TNIL:
              { // Log the nil and add it to the Sql query
                cLog->LogDebugExSafe("- Arg #$<Nil/Null>.", iCol);
                SqlSetError(sqlite3_bind_null(stmtData, iCol));
                break;
              } // Variable is userdata
              case LUA_TUSERDATA:
              { // Get reference to memory block, log it and push data to list
                const MemConst &mcRef =
                  LuaUtilGetClassRef<Asset>(lS, iParam, cAssets);
                cLog->LogDebugExSafe("- Arg #$<Asset/Blob> = $ bytes.",
                  iCol, mcRef.MemSize());
                SqlSetError(sqlite3_bind_blob(stmtData, iCol,
                  mcRef.MemPtr<char>(), UtilIntOrMax<int>(mcRef.MemSize()),
                  fcbSqliteTransient));
                break;
              } // Other variable (ignore)
              default: XC("Unsupported parameter type!",
                "Param", iParam, "LuaType", iType,
                "Typename", LuaBaseTypeName(lS, iType));
            } // Do the step if needed break if not needed or error
            if(!SqlDoExecuteParamCheckCommit(stmtData, iCol, iMax)) break;
          } // ...until no parameters left
          while(!LuaBaseIsNone(lS, ++iParam));
        }
      } // We can't add parameters so just execute the statement
      else SqlDoStep(stmtData);
    } // Get end query time to get total execution duration
    cdQuery = ivStart.CIDelta();
    // Report and return result
    return SqlReportResult();
  }
  /* -- Convert records to lua table --------------------------------------- */
  void SqlRecordsToLuaTable(lua_State*const lS)
  { // Create the table, we're creating a indexed/value array
    LuaUtilPushArray(lS, srKeys.size());
    const int iAIndex = LuaBaseGetTop(lS);
    // Memory id
    lua_Integer liId = 1;
    // For each table item
    for(const SqlRecordsMap &srmRef : srKeys)
    { // Table index
      LuaBasePushInt(lS, liId);
      // Create the table, we're creating non-indexed key/value pairs
      LuaUtilPushObject(lS, srmRef.size());
      const int iOIndex = LuaBaseGetTop(lS);
      // For each column data
      for(const SqlRecordsMapPair &srmpRef : srmRef)
      { // Get data list item
        const SqlData &sdRef = srmpRef.second;
        // Get type
        switch(sdRef.iType)
        { // Text?
          case SQLITE_TEXT:
            LuaUtilPushMem(lS, sdRef);
            break;
          // 64-bit integer?
          case SQLITE_INTEGER:
            LuaBasePushInt(lS, sdRef.MemReadInt<lua_Integer>());
            break;
          // 64-bit IEEE float?
          case SQLITE_FLOAT:
            LuaBasePushNum(lS, sdRef.MemReadInt<lua_Number>());
            break;
          // Raw data? Save as array
          case SQLITE_BLOB:
          { // Create memory block array class
            Asset &aRef = LuaUtilClassCreateRef<Asset>(lS, cAssets);
            // Initialise the memory block depending on if we have data
            if(sdRef.MemIsNotEmpty())
              aRef.MemInitData(sdRef.MemSize(), sdRef.MemPtr<void>());
            else aRef.MemInitBlank();
            // Done
            break;
          } // No data? Push a 'false' since we can't have 'nil' in keypairs.
          case SQLITE_NULL: LuaUtilPushFalse(lS); break;
          // Since we don't store anything invalid in srKeys, this will NEVER
          // get here, but we'll hard fail just incase. GCC needs the typecast.
          default: XC("Invalid record type in results!",
            "Record", liId, "Column", srmpRef.first, "Type", sdRef.iType);
            break;
        } // Push key name
        LuaBaseSetField(lS, iOIndex, srmpRef.first.data());
      } // Push key pair as integer table
      LuaBaseRawSet(lS, iAIndex);
      // Next result number
      ++liId;
    }
  }
  /* -- Reset last sql error, result and query time ------------------------ */
  void SqlReset() { SqlSetError(); srKeys.clear(); cdQuery = cd0; }
  /* -- Dispatch stored transaction with logging --------------------------- */
  template<typename ...VarArgs>
    int SqlExecute(const StdStringView &strvQuery, VarArgs &&...vaArgs)
  { // Ignore if nothing to dispatch
    if(strvQuery.empty()) return SQLITE_ERROR;
    // Log query, do execution and return result
    cLog->LogDebugExSafe("Sql executing '$'<$>...",
      strvQuery, strvQuery.size());
    SqlDoExecute(strvQuery, StdForward<VarArgs>(vaArgs)...);
    // Report and return result
    return SqlReportResult();
  }
  /* -- Dispatch stored transaction with logging but return success bool -- */
  template<typename ...VarArgs>
    bool SqlExecuteAndSuccess(const StdStringView &strvQuery,
      VarArgs &&...vaArgs)
  { return SqlExecute(strvQuery,
      StdForward<VarArgs>(vaArgs)...) == SQLITE_OK; }
  /* -- Check integrity ---------------------------------------------------- */
  bool SqlCheckIntegrity()
  { // Do check (We need a result so dont use SqlPragma())
    if(SqlExecute("PRAGMA integrity_check(1)"))
    { // Log and return failure
      cLog->LogWarningExSafe(
        "Sql failed integrity check failed because $ ($<$>)!",
        SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
      return false;
    } // Get result string. It should say 'ok' if everything went ok
    const StdString strResult{
      srKeys.cbegin()->cbegin()->second.MemToStringSafe() };
    if(strResult != "ok")
    { // Log and return failure
      cLog->LogWarningExSafe("Sql database corrupted: $", strResult);
      return false;
    } // Passed so return success
    cLog->LogInfoSafe("Sql integrity check passed.");
    return true;
  }
  /* -- Get page size ------------------------------------------------------ */
  uint64_t SqlGetPageSize()
  { // Get the database page size
    if(SqlExecute("PRAGMA page_size")) return StdMaxUInt64;
    // Return number of tables
    return srKeys.cbegin()->cbegin()->second.MemReadInt<uint64_t>();
  }
  /* -- Get number of pages ------------------------------------------------ */
  uint64_t SqlGetPages()
  { // Get the database page count
    if(SqlExecute("PRAGMA page_count")) return StdMaxUInt64;
    // Get reference to keys list
    const SqlRecordsMap &srmCount = *srKeys.cbegin();
    if(srmCount.size() != 1) return StdMaxUInt64;
    // Get first item
    const SqlRecordsMapConstIt srmciCount{ srmCount.cbegin() };
    if(srmciCount->first != "page_count") return StdMaxUInt64;
    // Return number of tables
    return srmciCount->second.MemReadInt<uint64_t>();
  }
  /* -- Get size of database ----------------------------------------------- */
  uint64_t SqlSize() { return SqlGetPageSize() * SqlGetPages(); }
  /* -- Return error string ------------------------------------------------ */
  const char *SqlGetErrorStr() const { return sqlite3_errmsg(sqlDB); }
  /* -- Return error code -------------------------------------------------- */
  int SqlGetError() const { return iError; }
  bool SqlIsErrorEqual(const int iWhat) const
    { return SqlGetError() == iWhat; }
  bool SqlIsErrorNotEqual(const int iWhat) const
    { return !SqlIsErrorEqual(iWhat); }
  bool SqlIsError() const { return SqlIsErrorNotEqual(SQLITE_OK); }
  bool SqlIsNoError() const { return !SqlIsError(); }
  bool SqlIsBusyError() const { return SqlIsErrorEqual(SQLITE_BUSY); }
  bool SqlIsReadOnlyError() const { return SqlIsErrorEqual(SQLITE_READONLY); }
  bool SqlIsBusyOrReadOnlyError() const
    { return SqlIsReadOnlyError() || SqlIsBusyError(); }
  bool SqlIsNotBusyOrReadOnlyError() const
    { return !SqlIsBusyOrReadOnlyError(); }
  const StdStringView &SqlGetErrorAsIdString() const
    { return SqlResultToString(SqlGetError()); }
  /* -- Return duration of last query -------------------------------------- */
  double SqlTime() const { return ClockDurationToDouble(cdQuery); }
  /* -- Return formatted query time ---------------------------------------- */
  StdString SqlTimeStr() const { return durShort.Parse(SqlTime()); }
  /* -- Returns if sql is in a transaction --------------------------------- */
  bool SqlNotActive() const { return sqlite3_get_autocommit(sqlDB) != 0; }
  bool SqlActive() const { return !SqlNotActive(); }
  /* -- Return string map of records --------------------------------------- */
  const SqlResult &SqlGetRecords() const { return srKeys; }
  /* -- Useful aliases ----------------------------------------------------- */
  int SqlBegin() { return SqlExecute("BEGIN TRANSACTION"); }
  int SqlEnd() { return SqlExecute("END TRANSACTION"); }
  int SqlDropTable(const StdStringView &ssvTable)
    { return SqlExecute(StrFormat("DROP table `$`", ssvTable)); }
  int SqlFlushTable(const StdStringView &ssvTable)
    { return SqlExecute(StrFormat("DELETE from `$`", ssvTable)); }
  int SqlOptimise() { return SqlExecute("VACUUM"); }
  int SqlAffected() const { return sqlite3_changes(sqlDB); }
  /* -- Process a count(*) requested --------------------------------------- */
  size_t SqlGetRecordCount(const StdStringView &ssvTable,
    const StdStringView &ssvCondition = cCommon->CommonBlank())
  { // Do a table count lookup. If succeeded and have records?
    if(SqlExecuteAndSuccess(StrFormat("SELECT count(*) FROM `$`$",
      ssvTable, ssvCondition)) && !srKeys.empty())
    { // Get reference to keys list and if we have one result?
      const SqlRecordsMap &srmRef = *srKeys.cbegin();
      if(srmRef.size() == 1)
      { // Get first item and if it's the count?
        const SqlRecordsMapConstIt srmciIt{ srmRef.cbegin() };
        if(srmciIt->first == "count(*)")
        { // Get result because we're going to clean up after
          const size_t stCount = srmciIt->second.MemReadInt<size_t>();
          // Clean up downloaded records
          SqlReset();
          // Return number of tables
          return stCount;
        } // Count(*) not found
      } // Result does not have one record
    } // Failed to execute query or no records, return failure
    return StdMaxSizeT;
  }
  /* -- Check if a table exists -------------------------------------------- */
  bool SqlIsTableExist(const StdStringView &ssvTable)
    { return SqlExecuteAndSuccess(
        "SELECT `name` FROM `sqlite_master` WHERE `type`='table' AND `name`=?",
        ssvTable) && !SqlGetRecords().empty(); }
  /* -- Flush all orphan statements ---------------------------------------- */
  size_t SqlFinalise() const
  { // Number of orphan transactions
    size_t stOrphan = 0;
    // Finalise all remaining statements until there are no more left
    while(sqlite3_stmt*const stmtData = sqlite3_next_stmt(sqlDB, nullptr))
      { sqlite3_finalize(stmtData); ++stOrphan; }
    // Return number of orphans
    return stOrphan;
  }
  /* ----------------------------------------------------------------------- */
  bool SqlCVarReadKeys()
  { // Read all variable names and if failed?
    if(SqlExecute(StrFormat("SELECT `$` from `$`",
         ctParent.strCVKeyColumn, ctParent.ssvCVTable)))
    { // Put in log and return nothing loaded
      cLog->LogWarningExSafe(
        "CVars failed to fetch cvar key names because $ ($)!",
        SqlGetErrorStr(), SqlGetError());
      return false;
    } // Write number of records read and return success
    cLog->LogDebugExSafe("Sql read $ key names from CVars table.",
      SqlGetRecords().size());
    return true;
  }
  /* ----------------------------------------------------------------------- */
  bool SqlCVarReadAll()
  { // Read all variables and if failed?
    if(SqlExecute(StrFormat("SELECT `$`,`$`,`$` from `$`",
         ctParent.strCVKeyColumn, ctParent.strCVFlagsColumn,
         ctParent.strCVValueColumn, ctParent.ssvCVTable)))
    { // Put in log and return nothing loaded
      cLog->LogWarningExSafe("Sql failed to read CVars table because $ ($)!",
        SqlGetErrorStr(), SqlGetError());
      return false;
    } // Write number of records read and return success
    cLog->LogDebugExSafe("Sql read $ records from CVars table.",
      SqlGetRecords().size());
    return true;
  }
  /* ----------------------------------------------------------------------- */
  CreateTableResult SqlCVarDropTable()
  { // If table doesn't exist then return that it doesn't exist
    if(!SqlIsTableExist(ctParent.ssvCVTable)) return CTR_OK_ALREADY;
    // Drop the SQL table and if failed?
    if(SqlDropTable(ctParent.ssvCVTable))
    { // Write error in console and return failure
      cLog->LogWarningExSafe(
        "Sql failed to destroy CVars table because $ ($)!",
        SqlGetErrorStr(), SqlGetError());
      return CTR_FAIL;
    } // Write success in console and return success
    cLog->LogDebugSafe("Sql destroyed CVars table.");
    return CTR_OK;
  }
  /* ----------------------------------------------------------------------- */
  CreateTableResult SqlCVarCreateTable()
  { // If table already exists then return success already
    if(SqlIsTableExist(ctParent.ssvCVTable)) return CTR_OK_ALREADY;
    // Create the SQL table for our settings if it does not exist
    if(SqlExecute(StrFormat(
         "CREATE table `$`("           // Table name
         "`$` TEXT UNIQUE NOT NULL,"   // Variable name
         "`$` INTEGER DEFAULT 0,"      // Value flags (crypt,comp,etc.)
         "`$` TEXT)",                  // Value (any type allowed)
         ctParent.ssvCVTable, ctParent.strCVKeyColumn,
         ctParent.strCVFlagsColumn, ctParent.strCVValueColumn)))
    { // Write error in console and return failure
      cLog->LogWarningExSafe("Sql failed to create CVars table because $ ($)!",
        SqlGetErrorStr(), SqlGetError());
      return CTR_FAIL;
    } // Write success in console and return success
    cLog->LogDebugSafe("Sql created CVars table.");
    return CTR_OK;
  }
  /* -- Drop and recreate LUA code cache table ----------------------------- */
  CreateTableResult SqlLuaCacheRebuildTable()
  { // If LUA code cache table exists?
    if(SqlIsTableExist(ctParent.ssvLCTable))
    { // Drop the SQL table and if failed?
      cLog->LogDebugSafe("Sql destroying the cache table...");
      if(SqlDropTable(ctParent.ssvLCTable))
      { // Write error in console and return failure
        cLog->LogWarningExSafe(
          "Sql failed to destroy cache table because $ ($)!",
          SqlGetErrorStr(), SqlGetError());
        return CTR_FAIL;
      } // Write success in console and return success
      cLog->LogDebugSafe("Sql destroyed cache table.");
    } // Create the SQL table for our settings if it does not exist
    cLog->LogDebugSafe("Sql creating the cache table...");
    if(SqlExecute(StrFormat(
         "CREATE table `$`("              // Table name
           "`$` INTEGER UNIQUE NOT NULL," // Code CRC value
           "`$` INTEGER NOT NULL,"        // Code update timestamp
           "`$` TEXT UNIQUE NOT NULL,"    // Code eference
           "`$` TEXT NOT NULL)",          // Code binary
         ctParent.ssvLCTable, ctParent.ssvLCCRCColumn,
         ctParent.ssvLCTimeColumn, ctParent.ssvLCRefColumn,
         ctParent.ssvLCCodeColumn)))
    { // Write error in console and return failure
      cLog->LogWarningExSafe(
        "Sql failed to create the cache table because $ ($)!",
        SqlGetErrorStr(), SqlGetError());
      return CTR_FAIL;
    } // Write success in console and return success
    cLog->LogDebugSafe("Sql created the cache table.");
    return CTR_OK;
  }
  /* -- Commit a string value to CVars table (cvar.hpp) -------------------- */
  bool SqlCVarCommitString(const StdString &strVar, const StdString &strVal)
    { return SqlExecute(StrFormat(
        "INSERT or REPLACE into `$`(`$`,`$`,`$`) VALUES(?,?,?)",
        ctParent.ssvCVTable, ctParent.strCVKeyColumn,
        ctParent.strCVFlagsColumn, ctParent.strCVValueColumn),
        strVar, SD_NONE.FlagGet<int>(), strVal) == SQLITE_OK; }
  /* -- Commit a raw data blob to CVars table (cvar.hpp) ------------------- */
  bool SqlCVarCommitBlob(const StdString &strVar, const MemConst &mcSrc)
    { return SqlExecute(StrFormat(
        "INSERT or REPLACE into `$`(`$`,`$`,`$`) VALUES(?,?,?)",
        ctParent.ssvCVTable, ctParent.strCVKeyColumn,
        ctParent.strCVFlagsColumn, ctParent.strCVValueColumn),
        strVar, SD_ENCRYPTED.FlagGet<int>(), mcSrc) == SQLITE_OK; }
  /* -- Purge a cvar from cvars table (cvars.hpp) -------------------------- */
  PurgeResult SqlCVarPurgeData(const char*const cpKey, const size_t stKey)
  { // Try to purge the cvar from the database and if it failed?
    if(!SqlExecuteAndSuccess("DELETE from `C` WHERE `K`=?", stKey, cpKey))
    { // Log the warning and return failure
      cLog->LogWarningExSafe("Sql failed to purge CVar '$' because $ ($)!",
        cpKey, SqlGetErrorStr(), SqlGetError());
      return PR_FAIL;
    } // Just return if no records were affected
    if(!SqlAffected()) return PR_OK_NC;
    // Report and return success
    cLog->LogDebugExSafe("Sql purged CVar '$' from database.", cpKey);
    return PR_OK;
  }
  /* ----------------------------------------------------------------------- */
  PurgeResult SqlCVarPurge(const StdString &strVar)
    { return SqlCVarPurgeData(strVar.data(), strVar.size()); }
  /* -- DeInit ------------------------------------------------------------- */
  void SqlDeInit()
  { // Do close the database
    SqlDoDeInit();
    // Database handle no longer valid
    sqlDB = nullptr;
    // Reset results
    SqlReset();
    // Temporary database boolean
    FlagClear(SF_ISTEMPDB);
  }
  /* -- Create new private key --------------------------------------------- */
  bool SqlCreatePrivateKeyNoDrop()
  { // Try to create the table that holds the private key and if failed?
    if(SqlExecute(StrFormat(
         "CREATE table `$`(`$` INTEGER NOT NULL,"
         "`$` INTEGER NOT NULL)",
      ctParent.ssvPKeyTable, ctParent.ssvPIndexColumn,
      ctParent.ssvPValueColumn)))
    { // Log failure and return
      cLog->LogWarningExSafe(
        "Sql failed to create key table because $ ($<$>)!",
        SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
      return false;
    } // Prepare statement to insert values into sql
    const StdString strInsert{
      StrFormat("INSERT into `$`(`$`,`$`) VALUES(?,?)",
        ctParent.ssvPKeyTable, ctParent.ssvPIndexColumn,
        ctParent.ssvPValueColumn) };
    // For each key part to write
    for(size_t stIndex = 0; stIndex < cCrypt->pkKey.qkData.size(); ++stIndex)
    { // Get private key value and if failed?
      const sqlite3_int64 llVal =
        static_cast<sqlite3_int64>(cCrypt->CryptReadPrivateKey(stIndex));
      if(!SqlExecuteAndSuccess(strInsert,
        static_cast<sqlite3_int64>(stIndex), llVal))
      { // Log failure and return failure
        cLog->LogWarningExSafe(
          "Sql failed to write key table at $ because $ ($<$>)!",
          stIndex, SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
        return false;
      }
    } // Log result and return success
    cLog->LogDebugSafe(
      "Sql wrote a new key table into database successfully!");
    return true;
  }
  /* -- Create new private key (drop first) -------------------------------- */
  bool SqlCreatePrivateKey()
  { // Generate a new private key
    cCrypt->CryptResetPrivateKey();
    // Try to drop the original private key table
    if(SqlDropTable(ctParent.ssvPKeyTable))
      cLog->LogWarningExSafe("Sql failed to drop key table because $ ($<$>)!",
        SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
    // Now create the private key table
    return SqlCreatePrivateKeyNoDrop();
  }
  /* -- Init database called from LuaLib ----------------------------------- */
  void SqlInit(const StdStringView &ssvDb)
  { // Set the name of the database with forced extension name
    NameSetA(ssvDb, "." UDB_EXTENSION);
    // Error if this file is same as the main database
    if(NameGet() == cSql->NameGet())
      XC("Reopen engine database denied!", "Name", NameGet());
    // Log initialisation
    cLog->LogDebugExSafe("Sql initialising database '$'...", NameGet());
    // Open database and throw error on failure
    sqlDB = SqlInitHandle(NameGet());
    if(SqlIsNotOpened() || SqlIsError())
    { // If we have a home directory
      if(cCmdLine->CmdLineIsHome())
      { // Try opened again from persist directory and return if succeeded
        NameSet(cCmdLine->CmdLineGetHome(NameGet()));
        sqlDB = SqlInitHandle(NameGet());
        if(SqlIsOpened() && SqlIsNoError()) goto SqlOpened;
      } // Throw exception as there is no alternative
      XCS("Failed to open or create database!",
        "Name",   NameGet(), "Error", SqlGetError(),
        "Reason", SqlGetErrorStr());
    } // Log successful initialisation and return success
    SqlOpened: cLog->LogInfoExSafe("Sql database '$' initialised.", NameGet());
  }
  /* -- Init core database called from cvar callback ----------------------- */
  bool SqlInitCore(const StdString &strPrefix)
  { // If named database is already opened
    if(SqlIsOpened() && strPrefix == NameGet())
    { // Put in console and return failure
      cLog->LogWarningExSafe("Sql skipped reinit of core db '$'.", strPrefix);
      return false;
    } // Log initialisation. Set filename using memory db name if empty
    const StdString &strDb =
      strPrefix.empty() ? ctParent.strMemoryDBName : strPrefix;
    cLog->LogDebugExSafe("Sql initialising core database '$'...", strDb);
    // Update flags from global if they changed
    FlagReset(ctParent.sFlags);
    // Set temporary database boolean if is a memory database
    if(strPrefix == ctParent.strMemoryDBName) FlagSet(SF_ISTEMPDB);
    // Open database with a temporary sqlite handle so if the open fails,
    // the old one stays intact. The cast of the sqlDBtemp for the last
    // parameter (VFS) that resolves to 'nullptr' is just to shut CppCheck up
    // with a false positive.
    sqlite3*const sqlDBtemp = SqlInitHandle(strDb);
    if(!sqlDBtemp || SqlIsError())
    { // Log error result and return failure with 'sqlDB' being preserved.
      cLog->LogWarningExSafe("Sql could not open core '$' because $ ($)!",
        strDb, SqlGetErrorStr(), SqlGetError());
      return false;
    } // Set to this database and set name
    sqlDB = sqlDBtemp;
    NameSet(strDb);
    // Reserve memory if required
    if(ctParent.iLookasideCount && ctParent.iLookasideSize)
    { // Perform reserve of memory and capture result
      SqlSetError(sqlite3_db_config(sqlDB, SQLITE_DBCONFIG_LOOKASIDE,
        nullptr, ctParent.iLookasideSize, ctParent.iLookasideCount));
      // If error occurred?
      if(SqlGetError() != SQLITE_OK)
      { // Show warning
        cLog->LogWarningExSafe("Sql could not preallocate $ ($x$) of "
          " lookaside memory because $ ($<$>)!",
          StrToBytes(ctParent.stLookaside), ctParent.iLookasideCount,
          StrToBytes(ctParent.iLookasideSize), SqlGetErrorStr(),
          SqlGetErrorAsIdString(), SqlGetError());
        // Clear error state
        SqlSetError();
      } // Show preallocation success
      else cLog->LogInfoExSafe("Sql preallocated $ ($x$) of lookaside memory.",
        StrToBytes(ctParent.stLookaside), ctParent.iLookasideCount,
        StrToBytes(ctParent.iLookasideSize));
    } // No reserve lookahead memory
    // Here we load the schema version. This tells us if the cvars and
    // private key layout is how we expect it to be. So if the table exists
    // we move to the part where we don't need to (re)create the table.
    if(!SqlIsTableExist(ctParent.ssvSKeyTable)) goto SchemaNoTable;
    // Check schema table record count
    switch(SqlGetRecordCount(ctParent.ssvSKeyTable))
    { // Error reading table?
      case StdMaxSizeT:
      { // Log failure and create a new private key
        cLog->LogWarningExSafe(
          "Sql failed to read schema table because $ ($<$>)!",
          SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
        goto SchemaDropTable;
      } // Any other value is not allowed
      default:
      { // Read schema version key and if failed?
        if(SqlExecute(StrFormat("SELECT `$` from `$` WHERE `$`=?",
             ctParent.ssvSValueColumn, ctParent.ssvSKeyTable,
             ctParent.ssvSIndexColumn), ctParent.ssvSVersionKey))
        { // Log failure and create a new private key
          cLog->LogWarningExSafe(
            "Sql failed to read schema version because $ ($<$>)!",
            SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
          goto SchemaDropTable;
        } // If not enough results?
        if(srKeys.empty())
        { // Log failure and create a new private key
          cLog->LogWarningSafe("Sql did find any schema version record!");
          goto SchemaDropTable;
        } // Get reference to version and check its valid
        const SqlData &sdRef = srKeys.front().cbegin()->second;
        if(sdRef.iType != SQLITE_INTEGER)
        { // Log failure and create new private key table
          cLog->LogWarningExSafe(
            "Sql schema version record type of $ not SQLITE_INTEGER!",
            sdRef.iType);
          goto SchemaDropTable;
        } // Read record data. It must be 8 bytes. If it isnt?
        if(sdRef.MemSize() != sizeof(sqlite3_int64))
        { // Log failure and create new private key table
          cLog->LogWarningExSafe(
            "Sql schema version record size of $ not correct size of $!",
            sdRef.MemSize(), sizeof(sqlite3_int64));
          break;
        } // Convert to integer and compare
        switch(const sqlite3_int64 llLVersion =
          sdRef.MemReadInt<sqlite3_int64>())
        { // Is our correct version?
          case llVersion:
            // Notify log of correct version
            cLog->LogDebugExSafe("Sql schema version $ verified!", llLVersion);
            break;
          // Is different version?
          default:
            // Notify log of version difference and create new version key
            cLog->LogWarningExSafe("Sql schema version of $ different from "
              "engine version of $!", llLVersion, llVersion);
            // Set updated to the new version
            goto SchemaSetup;
        } // Done
        goto SchemaCheckFinished;
      }
    } // Could not read new private key so setup new private key
    SchemaDropTable:
    // Try to drop the original private key table
    if(SqlDropTable(ctParent.ssvSKeyTable))
      cLog->LogWarningExSafe(
        "Sql failed to drop schema table because $ ($<$>)!",
        SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
    // Skipped dropping non-existant table
    SchemaNoTable:
    // Now try to create the table that holds the private key and if failed?
    if(!SqlExecuteAndSuccess(StrFormat(
          "CREATE table `$`(`$` TEXT UNIQUE NOT NULL,"
          "`$` INTEGER NOT NULL)",
          ctParent.ssvSKeyTable, ctParent.ssvSIndexColumn,
          ctParent.ssvSValueColumn)))
      cLog->LogWarningExSafe(
        "Sql failed to create schema table because $ ($<$>)!",
        SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
    // Skipped drop and recreation of existing table
    SchemaSetup:
    // Now try to create the table that holds the private key and if failed?
    if(!SqlExecuteAndSuccess(StrFormat(
          "INSERT or REPLACE into `$`(`$`,`$`) VALUES(?,?)",
          ctParent.ssvSKeyTable, ctParent.ssvSIndexColumn,
          ctParent.ssvSValueColumn), ctParent.ssvSVersionKey, llVersion))
      cLog->LogWarningExSafe(
        "Sql failed to insert schema version record because $ ($<$>)!",
        SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
    // Notify log of version update
    else cLog->LogInfoExSafe("Sql schema version updated to $.", llVersion);
    // Finished schema check
    SchemaCheckFinished:
    // Here we load the current or recreate a random private key. This private
    // key protects all CVars marked as PROTECTED with this key. The private
    // key only stays in the database and not anywhere else. Of course, keeping
    // the private key and the encrypted data together is pointless for true
    // encryption, but if someone really wanted your data, they'd find a more
    // brutal method regardless. It just delays the human-eye, human slowness
    // and won't show data in plain-text at least.
    if(!SqlIsTableExist(ctParent.ssvPKeyTable)) SqlCreatePrivateKeyNoDrop();
    // Check record count
    switch(const size_t stCount = SqlGetRecordCount(ctParent.ssvPKeyTable))
    { // Error reading table?
      case StdMaxSizeT:
      { // Log failure and create a new private key
        cLog->LogWarningExSafe(
          "Sql failed to read key table because $ ($<$>)!",
          SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
        SqlCreatePrivateKey();
        goto PrivateKeyFinished;
      } // Any other value is not allowed
      default:
      { // Log failure and create a new private key
        cLog->LogWarningExSafe("Sql key table corrupt ($ != $)!",
          stCount, cCrypt->pkKey.qkData.size());
        SqlCreatePrivateKey();
        goto PrivateKeyFinished;
      } // Read enough entries?
      case Crypt::stPkTotalCount:
      { // Read keys and if failed?
        if(SqlExecute(StrFormat("SELECT `$` from `$` ORDER BY `$` ASC",
          ctParent.ssvPValueColumn, ctParent.ssvPKeyTable,
          ctParent.ssvPIndexColumn)))
        { // Log failure and create a new private key
          cLog->LogWarningExSafe(
            "Sql failed to read key table because $ ($<$>)!",
            SqlGetErrorStr(), SqlGetErrorAsIdString(), SqlGetError());
          SqlCreatePrivateKey();
          goto PrivateKeyFinished;
        } // If not enough results?
        if(srKeys.size() != cCrypt->pkKey.qkData.size())
        { // Log failure and create a new private key
          cLog->LogWarningExSafe("Sql read only $ of $ key table records!",
            srKeys.size(), cCrypt->pkKey.qkData.size());
          SqlCreatePrivateKey();
          goto PrivateKeyFinished;
        } // Record index number
        size_t stIndex = 0;
        // Update the private key parts
        for(const SqlRecordsMap &rItem : srKeys)
        { // Get reference to data item and if it's not the right type?
          const SqlData &sdRef = rItem.cbegin()->second;
          if(sdRef.iType != SQLITE_INTEGER)
          { // Log failure and create new private key table
            cLog->LogWarningExSafe(
              "Sql key table at column $ not correct type ($)!",
              stIndex, sdRef.iType);
            SqlCreatePrivateKey();
            goto PrivateKeyFinished;
          } // Read record data. It must be 8 bytes. If it isnt?
          if(sdRef.MemSize() != sizeof(sqlite3_int64))
          { // Log failure and create new private key table
            cLog->LogWarningExSafe(
              "Sql key table at column $ expected $ not $ bytes!",
              stIndex, sizeof(sqlite3_int64), sdRef.MemSize());
            SqlCreatePrivateKey();
            goto PrivateKeyFinished;
          } // Read in the value to the private key table
          cCrypt->CryptWritePrivateKey(stIndex++,
            static_cast<uint64_t>(sdRef.MemReadInt<sqlite3_int64>()));
        } // Log result and return
        cLog->LogDebugSafe("Sql loaded key table from database successfully!");
      }
    } // Finish loading private key
    PrivateKeyFinished:
    // Log successfull initialisation and return success
    cLog->LogInfoExSafe("Sql core database '$' initialised.", NameGet());
    return true;
  }
  /* -- Constructor without registration ----------------------------------- */
  explicit Sql() :
    /* -- Initialisers ----------------------------------------------------- */
    ICHelperSql{ cSqls, this },        // Register the object in collector
    SerialSlave{ ctParent.Serial() },  // Initialise identification number
    SqlFlags{ ctParent.sFlags },       // Copy global sql flags
    sqlDB(nullptr),                    // No sql database handle yet
    iError(SQLITE_OK)                  // Initialise sqlite and store error
    /* -- No code ---------------------------------------------------------- */
    {}
  /* -- Destructor to close the database if opened ------------------------- */
  DTORHELPER(~Sql, SqlDoDeInit())
};/* ----------------------------------------------------------------------- */
/* -- Set a pragma on or off (used only with cvar callbacks) --------------- */
static CVarReturn SqlPragmaOnOff(const StdString &strVar, const bool bState)
  { cSql->SqlPragma(strVar, bState ? cSqls->ssvOn : cSqls->ssvOff);
    return ACCEPT; }
/* -- sql_retrycount cvar was modified ------------------------------------- */
static CVarReturn SqlRetryCountModified(const unsigned uCount)
  { return CVarSimpleSetInt(cSqls->uQueryRetries, uCount); }
/* -- sql_retrysuspend cvar was modified ----------------------------------- */
static CVarReturn SqlRetrySuspendModified(const uint64_t ullMilliseconds)
  { return CVarSimpleSetIntNLG(cSqls->cdRetry,
      milliseconds{ ullMilliseconds }, cd0, cd1S); }
/* -- sql_eraseempty cvar was modified ------------------------------------- */
static CVarReturn SqlDeleteEmptyDBModified(const bool bState)
  { cSqls->sFlags.FlagSetOrClear(SF_DELETEEMPTYDB, bState);
    return ACCEPT; }
/* -- sql_tempstore cvar was modified -------------------------------------- */
static CVarReturn SqlTempStoreModified(const StdString &strFile, StdString&)
{ // Prevent manipulating the query, do the query, then return success
  if(!StrIsAlpha(strFile)) return DENY;
  cSql->SqlPragma("temp_store", strFile);
  return ACCEPT;
}
/* -- sql_maxsize cvar was modified ---------------------------------------- */
static CVarReturn SqlMaxSizeModified(const uint64_t ullSize)
  { return ullSize ? (ullSize <= 4294967294 ?
      BoolToCVarReturn(cSql->SqlSetMaxSize(ullSize)) : DENY) : ACCEPT; }
/* -- Heap used ------------------------------------------------------------ */
static size_t SqlHeapUsed()
  { return static_cast<size_t>(sqlite3_memory_used()); }
/* -- sql_synchronous cvar was modified ------------------------------------ */
static CVarReturn SqlSynchronousModified(const bool bState)
  { return SqlPragmaOnOff("synchronous", bState); }
/* -- sql_journalmode cvar was modified ------------------------------------ */
static CVarReturn SqlJournalModeModified(const bool bState)
  { return SqlPragmaOnOff("journal_mode", bState); }
/* -- sql_autovacuum cvar was modified ------------------------------------- */
static CVarReturn SqlAutoVacuumModified(const bool bState)
  { return SqlPragmaOnOff("auto_vacuum", bState); }
/* -- sql_foreignkeys cvar was modified ------------------------------------ */
static CVarReturn SqlForeignKeysModified(const bool bState)
  { return SqlPragmaOnOff("foreign_keys", bState); }
/* -- sql_lockingmode cvar was modified ------------------------------------ */
static CVarReturn SqlLockingModeModified(const bool bState)
  { cSql->SqlPragma("locking_mode", bState ? "EXCLUSIVE" : "NORMAL");
    return ACCEPT; }
/* -- sql_incvacuum cvar was modified -------------------------------------- */
static CVarReturn SqlIncVacuumModified(const uint64_t ullVal)
  { cSql->SqlPragma(StrFormat("incremental_vacuum($)", ullVal));
    return ACCEPT; }
/* -- sql_lascount cvar was modified --------------------------------------- */
static CVarReturn SqlLookasideCountModified(const int iCount)
{ // Must not be less than 8 bytes, be divisible by 8 and no larger than 65536
  return !iCount ? ACCEPT :
    (iCount % CHAR_BIT == 0 ? CVarSimpleSetIntNLG(
      cSqls->iLookasideCount, iCount, CHAR_BIT, 65536) : DENY);
}
/* -- sql_lassize cvar was modified ---------------------------------------- */
static CVarReturn SqlLookasideSizeModified(const int iSize)
{ // If not set, the count must not be set too
  if(!iSize) return BoolToCVarReturn(!cSqls->iLookasideCount);
  // Update the new value
  cSqls->iLookasideSize = iSize;
  // Calculate total memory to be allocated
  cSqls->stLookaside =
    static_cast<size_t>(cSqls->iLookasideSize * cSqls->iLookasideCount);
  // Must be less than 2GB
  return BoolToCVarReturn(cSqls->stLookaside <= 2147418112);
}
/* -- sql_softlimit cvar was modified -------------------------------------- */
static CVarReturn SqlSetSoftLimit(const size_t stSize)
{ // Don't call anything if zero
  if(!stSize) return ACCEPT;
  // Set new soft heap limit and return failure if failed
  if(sqlite3_soft_heap_limit64(static_cast<sqlite3_int64>(stSize)) < 0)
    return DENY;
  // Show SQLite memory status if the size is under the current usage
  if(stSize > SqlHeapUsed())
    cLog->LogInfoExSafe("Sql soft heap limit set to $ with $ free.",
      StrToBytes(stSize), StrToBytes(stSize - SqlHeapUsed()));
  // Size os over the currnet usage os show warning
  else cLog->LogWarningExSafe("Sql soft heap limit set to $ with no free "
    "usage so performance may be reduced.", StrToBytes(stSize));
  // Success
  return ACCEPT;
}
/* -- sql_hardlimit cvar was modified -------------------------------------- */
static CVarReturn SqlSetHardLimit(const size_t stSize)
{ // Don't call anything if zero
  if(!stSize) return ACCEPT;
  // Set new hard heap limit and return failure if failed
  if(sqlite3_hard_heap_limit64(static_cast<sqlite3_int64>(stSize)) < 0)
    return DENY;
  // Show SQLite memory status if the size is under the current usage
  if(stSize > SqlHeapUsed())
    cLog->LogInfoExSafe("Sql hard heap limit set to $ with $ free.",
      StrToBytes(stSize), StrToBytes(stSize - SqlHeapUsed()));
  // Size os over the currnet usage os show warning
  else cLog->LogWarningExSafe("Sql hard heap limit set to $ with no free "
    "usage so subsequent operations may fail.", StrToBytes(stSize));
  // Success
  return ACCEPT;
}
/* -- sql_db cvar was modified --------------------------------------------- */
static CVarReturn SqlUdbFileModified(const StdString &strFile,
  StdString &strVar)
{ // Save original working directory and restore it when leaving scope
  const DirSaver dsSaver;
  // If the user did not specify anything?
  if(strFile.empty())
  { // Switch to executable directory
    if(!DirSetCWD(cSystem->ENGLoc())) return DENY;
    // Set database file with executable
    strVar = StrAppend(cSystem->ENGFile(), "." UDB_EXTENSION);
  } // If a memory database was requested? We allow it!
  else if(strFile == cSqls->strMemoryDBName) strVar = strFile;
  // If the user specified something?
  else
  { // Switch to original startup directory
    if(!DirSetCWD(cCmdLine->CmdLineGetStartupCWD())) return DENY;
    // Use theirs, but force UDB extension
    strVar = StrAppend(strFile, "." UDB_EXTENSION);
  } // Initialise the db and if succeeded?
  if(cSql->SqlInitCore(strVar))
  { // Set full path name of the database and return success
    SqlInitOK: strVar = StdMove(PathSplit{ strVar, true }.strFull);
    return ACCEPT_HANDLED;
  } // If we have a persistant directory?
  if(cCmdLine->CmdLineIsHome())
  { // Set a new filename in the users home directory
    strVar = cCmdLine->CmdLineGetHome(PathSplit{ strVar }.strFileExt);
    // Try opening that and if succeeded then return success
    if(cSql->SqlInitCore(strVar)) goto SqlInitOK;
  } // Use memory database instead
  strVar = cSqls->strMemoryDBName;
  // Now open the memory database which should ALWAYS succeed.
  return cSql->SqlInitCore(strVar) ? ACCEPT_HANDLED : DENY;
}
/* -- Initialise SQLite for the first time --------------------------------- */
static void SqlInit()
{ // Initialise SQLite and throw error if failed
  const int iCode = sqlite3_initialize();
  if(iCode != SQLITE_OK)
    XC("Failed to initialise SQLite!",
       "Error", iCode, "Reason", cSqls->elStrings.LukArrayGet(iCode));
}
/* ------------------------------------------------------------------------- */
static void SqlDeInit()
{ // Shutdown sqlite
  sqlite3_shutdown();
  // Clear private key
  cCrypt->CryptSetDefaultPrivateKey();
}
/* ------------------------------------------------------------------------- */
CTOR_END(Sqls, Sql, SQL, SqlInit(), SqlDeInit(),,
  elStrings{{                          // Init sqlite error strings list
    "OK",       /*00-01*/ "ERROR",     "INTERNAL", /*02-03*/ "PERM",
    "ABORT",    /*04-05*/ "BUSY",      "LOCKED",   /*06-07*/ "NOMEM",
    "READONLY", /*08-09*/ "INTERRUPT", "IOERR",    /*10-11*/ "CORRUPT",
    "NOTFOUND", /*12-13*/ "FULL",      "CANTOPEN", /*14-15*/ "PROTOCOL",
    "EMPTY",    /*16-17*/ "SCHEMA",    "TOOBIG",   /*18-19*/ "CONSTRAINT",
    "MISMATCH", /*20-21*/ "MISUSE",    "NOLFS",    /*22-23*/ "AUTH",
    "FORMAT",   /*24-25*/ "RANGE",     "NOTADB"    /*26---*/
  }, "UNKNOWN" },                      // Unknown sqlite error
  adrlStrings{{                        // Init 'can db be deleted' strings list
    "no tables",             /* 0-1 */ "no records",
    "temporary database",    /* 2-3 */ "option denied",
    "error reading tables",  /* 4-5 */ "tables exist",
    "error reading records", /* 6-7 */ "records exist"
  }, "unknown" },                      // Unknown reason
  strMemoryDBName{ ":memory:" },       // Create a memory database by default
  strCVKeyColumn{ "K" },               // Init name of cvars 'key' column
  strCVFlagsColumn{ "F" },             // Init name of cvars 'flags' column
  strCVValueColumn{ "V" },             // Init name of cvars 'value' column
  ssvCVTable{ "C" },                   // Init name of cvar table
  ssvLCTable{ "L" },                   // Init name of lua cache table
  ssvLCCRCColumn{ "C" },               // Init name of lua cache 'crc' column
  ssvLCTimeColumn{ "T" },              // Init name of lua cache 'time' column
  ssvLCRefColumn{ "R" },               // Init name of lua cache 'ref' column
  ssvLCCodeColumn{ "D" },              // Init name of lua cache 'data' column
  ssvOn{ "ON" },                       // Init "ON" static StdString
  ssvOff{ "OFF" },                     // Init "OFF" static StdString
  ssvPKeyTable{ "K" },                 // Init name of pvt key table
  ssvPIndexColumn{ "I" },              // Init name of pvt key 'index' column
  ssvPValueColumn{ "K" },              // Init name of pvt key 'value' column
  ssvSKeyTable{ "S" },                 // Init name of schema table
  ssvSIndexColumn{ "K" },              // Init name of schema 'key' column
  ssvSValueColumn{ "V" },              // Init name of schema 'value' column
  ssvSVersionKey{ "V" },               // Init name of version # key in schema
  iLookasideCount(0),                  // Initialised by cvar 'sql_lascount'
  iLookasideSize(0),                   // Initialised by cvar 'sql_lassize'
  stLookaside(0),                      // Initialised by above cvars
  uQueryRetries(3),                    // Initially 3 retries
  cdRetry{ cd1S })                     // Initially wait 1 second per retry
/* ------------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
