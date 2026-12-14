/* == ERROR.HPP ============================================================ **
** ######################################################################### **
** ## Mhatxotic Engine          (c) Mhatxotic Design, All Rights Reserved ## **
** ######################################################################### **
** ## This is a very useful class to handle errors and display useful     ## **
** ## data to help debug the error. It uses the C++11 variadic templates  ## **
** ## Use the XC() macro as a helper to build an error message with your  ## **
** ## chosen parameters to debug...                                       ## **
** ######################################################################### **
** ## Usage: XC(Reason, ["VarName", VarValue[, ...]])                     ## **
** ######################################################################### **
** ## []       ## Denotes an optional argument.                           ## **
** ## Reason   ## The reason for the error.                               ## **
** ## VarName  ## A user-defined identifier to the value.                 ## **
** ## VarValue ## The variable to translate into the resulting message.   ## **
** ## ...      ## An infinite amount more of variables can be specified.  ## **
** ######################################################################### **
** ========================================================================= */
#pragma once                           // Only one incursion allowed
/* ------------------------------------------------------------------------- */
namespace IError {                     // Start of private module namespace
/* -- Dependencies --------------------------------------------------------- */
using namespace ICommon::P;            using namespace IStd::P;
using namespace IString::P;            using namespace IUtfDecoder::P;
/* -- Helper plugin for C runtime errno checking --------------------------- */
struct ErrorPluginStandard final
{ /* -- Constructor to add C runtime error code ---------------------------- */
  explicit ErrorPluginStandard(StdOStringStream &osS)
    { osS << "\n+ Reason<" << StdGetError() << "> = \""
          << StrFromErrNo() << "\"."; }
};
/* -- Standard exception plugin that does nothing -------------------------- */
struct ErrorPluginGeneric final
  { explicit ErrorPluginGeneric(StdOStringStream&) {} };
/* -- The actual error handling class -------------------------------------- */
template<class Plugin>                 // The 'ErrorPlugin*" class
  requires StdIsClass<Plugin>          // Must be an actual class
class Error final :                    // All members initially private
  /* -- Base classes ------------------------------------------------------- */
  public StdException,                 // So we can capture as exception
  public StdString                     // String to store generated string
{ /* -- Private variables -------------------------------------------------- */
  StdOStringStream &osS;               // Error message builder
  /* -- Write left part of var --------------------------------------------- */
  void Init(const StdStringView &ssvName, const StdStringView &ssvType)
    { osS << "\n+ " << ssvName << '<' << ssvType << "> = "; }
  /* -- Show integer ------------------------------------------------------- */
  template<typename IntType, typename UIntType = StdMakeUnsigned<IntType>>
    requires StdIsIntegral<IntType> && StdIsUnsigned<UIntType>
  void Int(const StdStringView &ssvName, const StdStringView &ssvType,
    const IntType itVal)
  { // Write value and type to stream and then the human readable value
    Init(ssvName, ssvType);
    osS << StdIOSDec << itVal << " (0x" << StdIOSHex
        << static_cast<UIntType>(itVal) << ").";
  }
  /* -- Show float --------------------------------------------------------- */
  template<typename FloatType>
    void Float(const StdStringView &ssvName, const StdStringView &ssvType,
      const FloatType ftValue)
  { Init(ssvName, ssvType); osS << StdIOSFixed << ftValue << '.'; }
  /* -- Show STL string ---------------------------------------------------- */
  template<class StrType>
    void Str(const StdStringView &ssvName, const StdStringView &ssvType,
      StrType &&strValue)
  { // Initialise start of string
    Init(ssvName, ssvType);
    // String is empty? Write empty string label
    if(strValue.empty()) { osS << cCommon->CommonEmpty() << '.'; return; }
    // String is not displayable?
    if(strValue.front() < 32)
      { osS << cCommon->CommonInvalid() << '.'; return; }
    // Write first part of string preview
    osS << '\"' << strValue << '\"' << StdIOSDec
        << " [" << strValue.size();
    // Is a string view? (has no capacity())
    if constexpr(!StdIsSame<StdDecay<StrType>, StdStringView>)
      osS << '/' << strValue.capacity();
    // End of string preview
    osS << "].";
  }
  /* -- Last parameter processed ------------------------------------------- */
  void Param()
  { // Process custom plugin on generated error message
    const Plugin pPlugin{ osS };
    // Finalise the error message into string
    assign(osS.str());
    // It was just a functor cppcheck!
    static_cast<void>(pPlugin);
  }
  /* -- Process any type --------------------------------------------------- */
  template<size_t stA, typename AnyType, typename ...VarArgs>
    requires (stA > 0)
  void Param(const char (&caName)[stA], AnyType &&atValue, VarArgs &&...vaArgs)
  { // Make a string view of parameter since we have the size
    const StdStringView ssvName{ caName, stA - 1 };
    // Remove trash from type and if is integral or enum type?
    using AnyTypeNoRef = StdRemoveConstVolRef<AnyType>;
    using AnyTypeDecayed = StdDecay<AnyType>;
    if constexpr(StdIsIntegral<AnyTypeDecayed> || StdIsEnum<AnyTypeDecayed>)
    { // Is a boolean type?
      if constexpr(StdIsSame<AnyTypeDecayed, bool>)
      { // Initialise key name with a boolean type and make it human readable
        Init(ssvName, "Bool");
        osS << StrFromBoolTF(atValue) << '.';
      } // If the type is a readable unsigned character type?
      else if constexpr(StdIsSame<AnyTypeDecayed, unsigned char>)
      { // Initialise key name with a uchar type and make it human readable
        Int<unsigned>(ssvName, "UChar", static_cast<unsigned>(atValue));
        if(atValue > 32) osS << " '" << static_cast<char>(atValue) << "'.";
      } // If the type is a readable character type?
      else if constexpr(StdIsSame<AnyTypeDecayed, char>)
      { // Initialise key name with a char type and make it human readable
        Int<signed, unsigned>(ssvName, "Char", static_cast<int>(atValue));
        if(atValue > 32) osS << " '" << atValue << "'.";
      } // If it is a 64-bit integer type?
      else if constexpr(sizeof(AnyTypeDecayed) == sizeof(uint64_t))
      { // If it's signed or unsigned type?
        if constexpr(StdIsSigned<AnyTypeDecayed>)
          Int<int64_t, uint64_t>(ssvName, "Int64", atValue);
        else Int<uint64_t>(ssvName, "UInt64", atValue);
      } // If it is a 32-bit integer type?
      else if constexpr(sizeof(AnyTypeDecayed) == sizeof(uint32_t))
      { // If it's signed or unsigned type?
        if constexpr(StdIsSigned<AnyTypeDecayed>)
          Int<int32_t, uint32_t>(ssvName, "Int32", atValue);
        else Int<uint32_t>(ssvName, "UInt32", atValue);
      } // If it is a 16-bit integer type?
      else if constexpr(sizeof(AnyTypeDecayed) == sizeof(uint16_t))
      { // If it's signed or unsigned type?
        if constexpr(StdIsSigned<AnyTypeDecayed>)
          Int<int16_t, uint16_t>(ssvName, "Int16", atValue);
        else Int<uint16_t>(ssvName, "UInt16", atValue);
      } // If it is a 8-bit integer type?
      else if constexpr(sizeof(AnyTypeDecayed) == sizeof(uint8_t))
      { // If it's signed or unsigned type?
        if constexpr(StdIsSigned<AnyTypeDecayed>)
          Int<int64_t, uint64_t>(ssvName, "Int64", atValue);
        else Int<uint64_t>(ssvName, "UInt64", atValue);
      } // Impossible size but just incase.
      else static_assert(sizeof(atValue) == 0, "Unknown integral type!");
    } // Is a floating point type?
    else if constexpr(StdIsFloat<AnyTypeDecayed>)
    { // Is a 64-bit floating point number?
      if constexpr(sizeof(AnyTypeDecayed) == sizeof(double))
        Float(ssvName, "Float64", atValue);
      // Is a 32-bit floating point number?
      else if constexpr(sizeof(AnyTypeDecayed) == sizeof(float))
        Float(ssvName, "Float32", atValue);
      // Impossible size but just incase.
      else static_assert(sizeof(atValue) == 0, "Unknown float type!");
    } // Is a class type?
    else if constexpr(StdIsClass<AnyTypeDecayed>)
    { // Is 'StdString' type?
      if constexpr(StdIsSame<AnyTypeDecayed, StdString>)
        Str(ssvName, "Str", StdForward<AnyType>(atValue));
      // Is 'StdStringView' type?
      else if constexpr(StdIsSame<AnyTypeDecayed, StdStringView>)
        Str(ssvName, "StrV", StdForward<AnyType>(atValue));
      // Is 'StdWideString' type?
      else if constexpr(StdIsSame<AnyTypeDecayed, StdWideString>)
        Str(ssvName, "WStr", StdForward<AnyType>(atValue));
      // Is 'StdWideStringView' type?
      else if constexpr(StdIsSame<AnyTypeDecayed, StdWideStringView>)
        Str(ssvName, "WStrV", StdForward<AnyType>(atValue));
      // Is 'StdException' type?
      else if constexpr(StdIsSame<AnyTypeDecayed, StdException>)
        Str(ssvName, "Ex", StdStringView{ atValue.what() });
      // We don't support any other types yet
      else static_assert(sizeof(atValue) == 0, "Unknown class type!");
    } // Is an array type?
    else if constexpr(StdIsArray<AnyTypeNoRef>)
    { // Get the size of the text array and throw error if no size
      constexpr size_t stN = StdExtent<AnyTypeNoRef>;
      static_assert(stN > 0);
      // Initialise start of string
      Init(ssvName, "CStrArray");
      // Empty?
      if(!*atValue) osS << cCommon->CommonEmpty() << '.';
      // Displayable?
      else if(*atValue < 32) osS << cCommon->CommonInvalid() << '.';
      // Valid? Display and translation if neccesary
      else osS << '\"' << StdStringView{ atValue, stN - 1 } << "\" ["
               << stN << "].";
    } // Is a pointer type?
    else if constexpr(StdIsPointer<AnyTypeDecayed>)
    { // Completely strip
      using AnyTypeNoRefPtr =
        StdRemoveConstVolRef<
          StdRemovePointer<StdRemoveConstVolRef<AnyTypeDecayed>>>;
      if constexpr(StdIsSame<AnyTypeNoRefPtr, char>)
      { // Initialise start of string
        Init(ssvName, "CStr");
        // Get variable as a C-string
        if(!atValue) osS << cCommon->CommonNull() << '.';
        // Empty?
        else if(!*atValue) osS << cCommon->CommonEmpty() << '.';
        // Displayable?
        else if(*atValue < 32) osS << cCommon->CommonInvalid() << '.';
        // Valid? Display and translation if neccesary
        else osS << '\"' << atValue << "\".";
      } // If it's a wide char pointer type?
      else if constexpr(StdIsSame<AnyTypeNoRefPtr, wchar_t>)
      { // Initialise start of string
        Init(ssvName, "WCStr");
        // Get variable as a C-string
        if(!atValue) osS << cCommon->CommonNull() << '.';
        // Empty?
        else if(!*atValue) osS << cCommon->CommonEmpty() << '.';
        // Displayable?
        else if(*atValue < 32) osS << cCommon->CommonInvalid() << '.';
        // Valid? Display and translation if neccesary
        else osS << '\"' << UtfFromWide(StdWideStringView{ atValue }) << "\".";
      } // Anything else we can just print the address
      else
      { // Initialise name
        Init(ssvName, "Ptr");
         // Get variable as a C-string
        if(!atValue) osS << cCommon->CommonNull();
        // Valid? Display and translation if neccesary
#if defined(WINDOWS)                   // Using Windows?
        else osS << "0x" << atValue;   // Windows doesn't put in 0x for us
#else                                  // Using anything but Windows?
        else osS << atValue;           // Already puts in 0x for us
#endif                                 // Windows check
        // Add full stop
        osS << '.';
      }
    } // Unknown type was sent in a exception constructor
    else static_assert(sizeof(AnyType) == 0, "Invalid type!");
    // Process more parameters
    Param(StdForward<VarArgs>(vaArgs)...);
  }
  /* -- Get message ------------------------------------------------ */ public:
  virtual const char *what() const noexcept override { return data(); }
  /* -- Prepare error message constructor with C-string--------------------- */
  template<typename AnyType, typename ...VarArgs>
    Error(AnyType &&aErrMsg, VarArgs &&...vaArgs) :
      osS(cCommon->o.StreamReset())
  { // If is an exception object? Push the string of it
    if constexpr(StdIsSame<StdDecay<AnyType>, StdException>)
      osS << aErrMsg.what();
    // Let ostringstream handle the value
    else osS << aErrMsg;
    // Process key, value components
    Param(StdForward<VarArgs>(vaArgs)...);
  }
};
/* ------------------------------------------------------------------------- */
namespace P {                          // Start of public module namespace
/* -- Generic error plugin which shows no extra detail --------------------- */
using ErrorGeneric = Error<ErrorPluginGeneric>;
#define XC(r,...) throw ErrorGeneric(r,##__VA_ARGS__)
/* -- Standard error plugin which shows errno and errno string ------------- */
using ErrorStandard = Error<ErrorPluginStandard>;
#define XCL(r,...) throw ErrorStandard(r,##__VA_ARGS__)
/* ------------------------------------------------------------------------- */
}                                      // End of public module namespace
/* ------------------------------------------------------------------------- */
}                                      // End of private module namespace
/* == EoF =========================================================== EoF == */
