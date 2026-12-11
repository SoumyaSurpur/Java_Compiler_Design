/*
 * ============================================================================
 * Mini JVM: Implementation of Lightweight Java Virtual Machine for Arithmetic
 * ============================================================================
 *
 * This implementation provides:
 *   - Component A: BytecodeLoader for parsing CAFEBABE .class binaries
 *   - Component B: OperandStack with push/pop, underflow/overflow safety
 *   - Component C: ExecutionEngine with instruction loop for JVM arithmetic opcodes
 *   - Component D: Arithmetic Execution (+, -, *, /, %) with safe Div-by-Zero
 *   - Component E: Native Output handling for System.out.println() and print()
 * ============================================================================
 */

#include "mini_jvm.h"

#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <sstream>
#include <cstring>
#include <climits>
#include <cmath>

namespace minijvm {

// ── Value toString ──────────────────────────────────────────────────────────
std::string VMValue::toString() const {
    switch (type) {
        case ValueType::INTEGER:   return std::to_string(intVal);
        case ValueType::FLOAT: {
            std::ostringstream ss;
            ss << floatVal;
            return ss.str();
        }
        case ValueType::STRING:    return "\"" + strVal + "\"";
        case ValueType::REFERENCE: return "[Ref: " + strVal + "]";
    }
    return "";
}

// ── Big-Endian Byte Reader ──────────────────────────────────────────────────
class ByteReader {
private:
    const std::vector<uint8_t>& data;
    size_t position = 0;

public:
    explicit ByteReader(const std::vector<uint8_t>& bytes) : data(bytes) {}

    uint8_t readU1() {
        if (position >= data.size()) {
            throw std::runtime_error("Unexpected end of class file.");
        }
        return data[position++];
    }

    uint16_t readU2() {
        uint16_t v = readU1();
        v = (v << 8) | readU1();
        return v;
    }

    uint32_t readU4() {
        uint32_t v = readU2();
        v = (v << 16) | readU2();
        return v;
    }

    uint64_t readU8() {
        uint64_t v = readU4();
        v = (v << 32) | readU4();
        return v;
    }

    std::vector<uint8_t> readBytes(size_t count) {
        if (count > data.size() - position) {
            throw std::runtime_error("Invalid byte slice length in class file.");
        }
        std::vector<uint8_t> result(data.begin() + position, data.begin() + position + count);
        position += count;
        return result;
    }

    void skip(size_t count) {
        if (count > data.size() - position) {
            throw std::runtime_error("Invalid skip offset in class file.");
        }
        position += count;
    }

    size_t remaining() const { return data.size() - position; }
};

// ── Component A: Bytecode Loader ────────────────────────────────────────────
bool BytecodeLoader::load(const std::string& filename) {
    try {
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "[Mini JVM Loader] Cannot open class file: " << filename << "\n";
            return false;
        }

        std::vector<uint8_t> data(
            (std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>()
        );

        if (data.empty()) {
            std::cerr << "[Mini JVM Loader] Class file is empty: " << filename << "\n";
            return false;
        }

        return parse(data);
    } catch (const std::exception& e) {
        std::cerr << "[Mini JVM Loader] Error reading class file: " << e.what() << "\n";
        return false;
    }
}

std::string BytecodeLoader::getUtf8(uint16_t index) const {
    if (index == 0 || index >= constantPool.size()) return "";
    if (constantPool[index].tag != 1) return "";
    return constantPool[index].utf8;
}

std::string BytecodeLoader::getClassName(uint16_t index) const {
    if (index == 0 || index >= constantPool.size()) return "";
    if (constantPool[index].tag != 7) return "";
    return getUtf8(constantPool[index].a);
}

std::string BytecodeLoader::getString(uint16_t index) const {
    if (index == 0 || index >= constantPool.size()) return "";
    if (constantPool[index].tag == 8) return getUtf8(constantPool[index].a);
    if (constantPool[index].tag == 1) return constantPool[index].utf8;
    return "";
}

int32_t BytecodeLoader::getInteger(uint16_t index) const {
    if (index == 0 || index >= constantPool.size()) return 0;
    if (constantPool[index].tag != 3) return 0;
    return constantPool[index].intVal;
}

float BytecodeLoader::getFloat(uint16_t index) const {
    if (index == 0 || index >= constantPool.size()) return 0.0f;
    if (constantPool[index].tag != 4) return 0.0f;
    return constantPool[index].floatVal;
}

const MethodInfo* BytecodeLoader::findMethod(const std::string& name, const std::string& desc) const {
    for (const auto& m : methods) {
        if (m.name == name) {
            if (desc.empty() || m.descriptor == desc) {
                return &m;
            }
        }
    }
    return nullptr;
}

bool BytecodeLoader::parse(const std::vector<uint8_t>& data) {
    ByteReader reader(data);

    // 1. Verify Magic Number: 0xCAFEBABE
    uint32_t magic = reader.readU4();
    if (magic != 0xCAFEBABE) {
        std::cerr << "[Mini JVM Loader] Invalid magic number: 0x" << std::hex << magic << " (expected 0xCAFEBABE)\n";
        return false;
    }

    // 2. Read Versions
    minorVersion = reader.readU2();
    majorVersion = reader.readU2();

    // 3. Read Constant Pool
    uint16_t cpCount = reader.readU2();
    constantPool.clear();
    constantPool.resize(cpCount);

    for (uint16_t i = 1; i < cpCount; ++i) {
        CPEntry& entry = constantPool[i];
        entry.tag = reader.readU1();

        switch (entry.tag) {
            case 1: { // CONSTANT_Utf8
                uint16_t length = reader.readU2();
                std::vector<uint8_t> bytes = reader.readBytes(length);
                entry.utf8.assign(bytes.begin(), bytes.end());
                break;
            }
            case 3: { // CONSTANT_Integer
                uint32_t u4 = reader.readU4();
                entry.intVal = static_cast<int32_t>(u4);
                break;
            }
            case 4: { // CONSTANT_Float
                uint32_t u4 = reader.readU4();
                std::memcpy(&entry.floatVal, &u4, sizeof(float));
                break;
            }
            case 5:   // CONSTANT_Long (takes 2 slots)
            case 6: { // CONSTANT_Double (takes 2 slots)
                reader.readU8();
                i++; // Skip the second 8-byte slot as per JVM specification
                break;
            }
            case 7:   // CONSTANT_Class
            case 8:   // CONSTANT_String
            case 16:  // CONSTANT_MethodType
            case 19:  // CONSTANT_Module
            case 20:  // CONSTANT_Package
                entry.a = reader.readU2();
                break;

            case 9:   // CONSTANT_Fieldref
            case 10:  // CONSTANT_Methodref
            case 11:  // CONSTANT_InterfaceMethodref
            case 12:  // CONSTANT_NameAndType
            case 17:  // CONSTANT_Dynamic
            case 18:  // CONSTANT_InvokeDynamic
                entry.a = reader.readU2();
                entry.b = reader.readU2();
                break;

            case 15:  // CONSTANT_MethodHandle
                entry.a = reader.readU1();
                entry.b = reader.readU2();
                break;

            default:
                std::cerr << "[Mini JVM Loader] Unsupported CP tag: " << (int)entry.tag << "\n";
                return false;
        }
    }

    // 4. Access flags & class identity
    reader.readU2(); // access_flags
    uint16_t thisClassIdx = reader.readU2();
    reader.readU2(); // super_class
    className = getClassName(thisClassIdx);

    // 5. Skip interfaces
    uint16_t interfaceCount = reader.readU2();
    reader.skip(static_cast<size_t>(interfaceCount) * 2);

    // 6. Skip fields
    uint16_t fieldCount = reader.readU2();
    for (uint16_t i = 0; i < fieldCount; ++i) {
        reader.readU2(); // access_flags
        reader.readU2(); // name_index
        reader.readU2(); // descriptor_index
        uint16_t attrCount = reader.readU2();
        for (uint16_t j = 0; j < attrCount; ++j) {
            reader.readU2(); // attribute_name_index
            uint32_t len = reader.readU4();
            reader.skip(len);
        }
    }

    // 7. Read Methods and Code attributes
    uint16_t methodCount = reader.readU2();
    methods.clear();

    for (uint16_t i = 0; i < methodCount; ++i) {
        MethodInfo method;
        method.accessFlags = reader.readU2();
        uint16_t nameIdx = reader.readU2();
        uint16_t descIdx = reader.readU2();
        method.name = getUtf8(nameIdx);
        method.descriptor = getUtf8(descIdx);

        uint16_t attrCount = reader.readU2();
        for (uint16_t j = 0; j < attrCount; ++j) {
            uint16_t attrNameIdx = reader.readU2();
            uint32_t attrLen = reader.readU4();
            std::string attrName = getUtf8(attrNameIdx);

            std::vector<uint8_t> attrData = reader.readBytes(attrLen);

            if (attrName == "Code") {
                ByteReader codeReader(attrData);
                method.maxStack = codeReader.readU2();
                method.maxLocals = codeReader.readU2();
                uint32_t codeLen = codeReader.readU4();
                method.code = codeReader.readBytes(codeLen);

                // Exception table
                uint16_t excCount = codeReader.readU2();
                codeReader.skip(static_cast<size_t>(excCount) * 8);

                // Sub-attributes (e.g., LineNumberTable, StackMapTable)
                uint16_t subAttrCount = codeReader.readU2();
                for (uint16_t k = 0; k < subAttrCount; ++k) {
                    codeReader.readU2();
                    uint32_t subLen = codeReader.readU4();
                    codeReader.skip(subLen);
                }
            }
        }

        methods.push_back(method);
    }

    return true;
}

// ── Component B: Operand Stack ──────────────────────────────────────────────
OperandStack::OperandStack(size_t maxCap) : maxCapacity_(maxCap > 0 ? maxCap : 256) {}

void OperandStack::push(const VMValue& val) {
    if (stack_.size() >= maxCapacity_) {
        throw std::runtime_error("java.lang.StackOverflowError: Operand stack overflow (capacity=" +
                                 std::to_string(maxCapacity_) + ")");
    }
    stack_.push_back(val);
}

void OperandStack::pushInt(int32_t val) {
    push(VMValue::ofInt(val));
}

void OperandStack::pushFloat(float val) {
    push(VMValue::ofFloat(val));
}

void OperandStack::pushRef(const std::string& ref) {
    push(VMValue::ofRef(ref));
}

void OperandStack::pushString(const std::string& str) {
    push(VMValue::ofString(str));
}

VMValue OperandStack::pop() {
    if (stack_.empty()) {
        throw std::runtime_error("java.lang.IllegalStateException: Operand stack underflow.");
    }
    VMValue val = stack_.back();
    stack_.pop_back();
    return val;
}

int32_t OperandStack::popInt() {
    VMValue val = pop();
    if (val.type == ValueType::INTEGER) return val.intVal;
    if (val.type == ValueType::FLOAT) return static_cast<int32_t>(val.floatVal);
    throw std::runtime_error("Invalid stack type: expected integer, got " + val.toString());
}

float OperandStack::popFloat() {
    VMValue val = pop();
    if (val.type == ValueType::FLOAT) return val.floatVal;
    if (val.type == ValueType::INTEGER) return static_cast<float>(val.intVal);
    throw std::runtime_error("Invalid stack type: expected float, got " + val.toString());
}

VMValue OperandStack::peek() const {
    if (stack_.empty()) {
        throw std::runtime_error("java.lang.IllegalStateException: Operand stack underflow on peek.");
    }
    return stack_.back();
}

std::string OperandStack::dump() const {
    std::ostringstream ss;
    ss << "[";
    for (size_t i = 0; i < stack_.size(); ++i) {
        if (i > 0) ss << ", ";
        ss << stack_[i].toString();
    }
    ss << "]";
    return ss.str();
}

// ── Local Variables ─────────────────────────────────────────────────────────
LocalVariables::LocalVariables(size_t count) {
    locals_.resize(count > 0 ? count : 16, VMValue::ofInt(0));
}

void LocalVariables::set(size_t index, const VMValue& val) {
    if (index >= locals_.size()) {
        locals_.resize(index + 1, VMValue::ofInt(0));
    }
    locals_[index] = val;
}

void LocalVariables::setInt(size_t index, int32_t val) {
    set(index, VMValue::ofInt(val));
}

VMValue LocalVariables::get(size_t index) const {
    if (index >= locals_.size()) {
        return VMValue::ofInt(0);
    }
    return locals_[index];
}

int32_t LocalVariables::getInt(size_t index) const {
    VMValue v = get(index);
    if (v.type == ValueType::INTEGER) return v.intVal;
    if (v.type == ValueType::FLOAT) return static_cast<int32_t>(v.floatVal);
    return 0;
}

// ── Top-level Mini JVM Facade ───────────────────────────────────────────────
MiniJVM::MiniJVM() {}

bool MiniJVM::loadClass(const std::string& classFilePath) {
    hasError_ = false;
    errorMessage_.clear();
    programOutput_.str("");
    programOutput_.clear();
    executionLog_.str("");
    executionLog_.clear();

    return loader_.load(classFilePath);
}

bool MiniJVM::execute(const std::string& methodName, bool trace) {
    const MethodInfo* method = loader_.findMethod(methodName);
    if (!method) {
        // Also try signature with ([Ljava/lang/String;)V
        method = loader_.findMethod(methodName, "([Ljava/lang/String;)V");
    }

    if (!method) {
        hasError_ = true;
        errorMessage_ = "Method '" + methodName + "' not found in class " + loader_.className;
        executionLog_ << "[Mini JVM] " << errorMessage_ << "\n";
        return false;
    }

    return executeMethod(*method, trace);
}

// ── Component C, D, E: Execution Engine & Arithmetic Interpreter ────────────
bool MiniJVM::executeMethod(const MethodInfo& method, bool trace) {
    size_t cap = (method.maxStack > 0) ? method.maxStack + 16 : 64;
    OperandStack stack(cap);
    LocalVariables locals((method.maxLocals > 0) ? method.maxLocals : 16);

    const std::vector<uint8_t>& code = method.code;
    size_t pc = 0;

    executionLog_ << "================================================================================\n";
    executionLog_ << "                MINI JVM EXECUTION ENGINE                                      \n";
    executionLog_ << "  Class  : " << loader_.className << "\n";
    executionLog_ << "  Method : " << method.name << " " << method.descriptor << "\n";
    executionLog_ << "  Stack  : max=" << method.maxStack << " | Locals: max=" << method.maxLocals << "\n";
    executionLog_ << "  Code   : " << code.size() << " bytes\n";
    executionLog_ << "================================================================================\n";

    try {
        while (pc < code.size()) {
            size_t instrStart = pc;
            uint8_t opcode = code[pc++];

            switch (opcode) {

                // ── 0x00: nop ────────────────────────────────────────────────
                case 0x00: {
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] nop\n";
                    break;
                }

                // ── 0x01: aconst_null ────────────────────────────────────────
                case 0x01: {
                    stack.pushRef("null");
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] aconst_null -> Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x02..0x08: iconst_<i> (-1, 0, 1, 2, 3, 4, 5) ────────────
                case 0x02: { // iconst_m1
                    stack.pushInt(-1);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] iconst_m1 -> pushed -1 | Stack: " << stack.dump() << "\n";
                    break;
                }
                case 0x03: { // iconst_0
                    stack.pushInt(0);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] iconst_0 -> pushed 0 | Stack: " << stack.dump() << "\n";
                    break;
                }
                case 0x04: { // iconst_1
                    stack.pushInt(1);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] iconst_1 -> pushed 1 | Stack: " << stack.dump() << "\n";
                    break;
                }
                case 0x05: { // iconst_2
                    stack.pushInt(2);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] iconst_2 -> pushed 2 | Stack: " << stack.dump() << "\n";
                    break;
                }
                case 0x06: { // iconst_3
                    stack.pushInt(3);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] iconst_3 -> pushed 3 | Stack: " << stack.dump() << "\n";
                    break;
                }
                case 0x07: { // iconst_4
                    stack.pushInt(4);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] iconst_4 -> pushed 4 | Stack: " << stack.dump() << "\n";
                    break;
                }
                case 0x08: { // iconst_5
                    stack.pushInt(5);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] iconst_5 -> pushed 5 | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x0B..0x0D: fconst_0, fconst_1, fconst_2 ─────────────────
                case 0x0B: stack.pushFloat(0.0f); break;
                case 0x0C: stack.pushFloat(1.0f); break;
                case 0x0D: stack.pushFloat(2.0f); break;

                // ── 0x10: bipush <byte> (signed 8-bit integer) ───────────────
                case 0x10: {
                    if (pc >= code.size()) throw std::runtime_error("Truncated bipush instruction.");
                    int8_t b = static_cast<int8_t>(code[pc++]);
                    int32_t val = static_cast<int32_t>(b);
                    stack.pushInt(val);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] bipush " << val
                                             << " -> pushed " << val << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x11: sipush <byte1> <byte2> (signed 16-bit integer) ─────
                case 0x11: {
                    if (pc + 1 >= code.size()) throw std::runtime_error("Truncated sipush instruction.");
                    int16_t s = static_cast<int16_t>((code[pc] << 8) | code[pc + 1]);
                    pc += 2;
                    int32_t val = static_cast<int32_t>(s);
                    stack.pushInt(val);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] sipush " << val
                                             << " -> pushed " << val << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x12: ldc <index> (Load constant from CP) ────────────────
                case 0x12: {
                    if (pc >= code.size()) throw std::runtime_error("Truncated ldc instruction.");
                    uint8_t index = code[pc++];
                    if (index >= loader_.constantPool.size()) throw std::runtime_error("Invalid ldc constant pool index.");
                    const CPEntry& cp = loader_.constantPool[index];
                    if (cp.tag == 3) {
                        stack.pushInt(cp.intVal);
                        if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] ldc #" << (int)index
                                                 << " (int " << cp.intVal << ") | Stack: " << stack.dump() << "\n";
                    } else if (cp.tag == 4) {
                        stack.pushFloat(cp.floatVal);
                        if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] ldc #" << (int)index
                                                 << " (float " << cp.floatVal << ") | Stack: " << stack.dump() << "\n";
                    } else if (cp.tag == 8) {
                        std::string s = loader_.getString(index);
                        stack.pushString(s);
                        if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] ldc #" << (int)index
                                                 << " (string \"" << s << "\") | Stack: " << stack.dump() << "\n";
                    } else {
                        throw std::runtime_error("Unsupported ldc constant tag: " + std::to_string(cp.tag));
                    }
                    break;
                }

                // ── 0x13: ldc_w <index16> ────────────────────────────────────
                case 0x13: {
                    if (pc + 1 >= code.size()) throw std::runtime_error("Truncated ldc_w instruction.");
                    uint16_t index = (code[pc] << 8) | code[pc + 1];
                    pc += 2;
                    if (index >= loader_.constantPool.size()) throw std::runtime_error("Invalid ldc_w constant pool index.");
                    const CPEntry& cp = loader_.constantPool[index];
                    if (cp.tag == 3) stack.pushInt(cp.intVal);
                    else if (cp.tag == 4) stack.pushFloat(cp.floatVal);
                    else if (cp.tag == 8) stack.pushString(loader_.getString(index));
                    else throw std::runtime_error("Unsupported ldc_w constant tag: " + std::to_string(cp.tag));
                    break;
                }

                // ── 0x15: iload <index> ──────────────────────────────────────
                case 0x15: {
                    if (pc >= code.size()) throw std::runtime_error("Truncated iload instruction.");
                    uint8_t idx = code[pc++];
                    int32_t val = locals.getInt(idx);
                    stack.pushInt(val);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] iload " << (int)idx
                                             << " -> loaded " << val << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x1A..0x1D: iload_0, iload_1, iload_2, iload_3 ───────────
                case 0x1A: case 0x1B: case 0x1C: case 0x1D: {
                    uint8_t idx = opcode - 0x1A;
                    int32_t val = locals.getInt(idx);
                    stack.pushInt(val);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] iload_" << (int)idx
                                             << " -> loaded " << val << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x17, 0x22..0x25: fload, fload_<n> ───────────────────────
                case 0x17: {
                    uint8_t idx = code[pc++];
                    stack.push(locals.get(idx));
                    break;
                }
                case 0x22: case 0x23: case 0x24: case 0x25: {
                    uint8_t idx = opcode - 0x22;
                    stack.push(locals.get(idx));
                    break;
                }

                // ── 0x19, 0x2A..0x2D: aload, aload_<n> ───────────────────────
                case 0x19: {
                    uint8_t idx = code[pc++];
                    stack.push(locals.get(idx));
                    break;
                }
                case 0x2A: case 0x2B: case 0x2C: case 0x2D: {
                    uint8_t idx = opcode - 0x2A;
                    stack.push(locals.get(idx));
                    break;
                }

                // ── 0x36: istore <index> ─────────────────────────────────────
                case 0x36: {
                    if (pc >= code.size()) throw std::runtime_error("Truncated istore instruction.");
                    uint8_t idx = code[pc++];
                    int32_t val = stack.popInt();
                    locals.setInt(idx, val);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] istore " << (int)idx
                                             << " -> stored " << val << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x3B..0x3E: istore_0, istore_1, istore_2, istore_3 ───────
                case 0x3B: case 0x3C: case 0x3D: case 0x3E: {
                    uint8_t idx = opcode - 0x3B;
                    int32_t val = stack.popInt();
                    locals.setInt(idx, val);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] istore_" << (int)idx
                                             << " -> stored " << val << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x38, 0x43..0x46: fstore, fstore_<n> ─────────────────────
                case 0x38: {
                    uint8_t idx = code[pc++];
                    locals.set(idx, stack.pop());
                    break;
                }
                case 0x43: case 0x44: case 0x45: case 0x46: {
                    uint8_t idx = opcode - 0x43;
                    locals.set(idx, stack.pop());
                    break;
                }

                // ── 0x3A, 0x4B..0x4E: astore, astore_<n> ─────────────────────
                case 0x3A: {
                    uint8_t idx = code[pc++];
                    locals.set(idx, stack.pop());
                    break;
                }
                case 0x4B: case 0x4C: case 0x4D: case 0x4E: {
                    uint8_t idx = opcode - 0x4B;
                    locals.set(idx, stack.pop());
                    break;
                }

                // ── 0x57..0x59: Stack manipulation (pop, pop2, dup) ──────────
                case 0x57: { // pop
                    stack.pop();
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] pop\n";
                    break;
                }
                case 0x58: { // pop2
                    stack.pop();
                    stack.pop();
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] pop2\n";
                    break;
                }
                case 0x59: { // dup
                    VMValue top = stack.peek();
                    stack.push(top);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] dup -> duplicated " << top.toString() << "\n";
                    break;
                }

                // ── Component D: Arithmetic Instructions ─────────────────────

                // ── Integer boolean/bitwise operations ─────────────────────
                case 0x7E: { // iand
                    int32_t b = stack.popInt(), a = stack.popInt();
                    stack.pushInt(a & b);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart
                                             << "] iand: " << a << " & " << b << "\\n";
                    break;
                }
                case 0x80: { // ior
                    int32_t b = stack.popInt(), a = stack.popInt();
                    stack.pushInt(a | b);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart
                                             << "] ior: " << a << " | " << b << "\\n";
                    break;
                }
                case 0x82: { // ixor (also used to implement boolean NOT)
                    int32_t b = stack.popInt(), a = stack.popInt();
                    stack.pushInt(a ^ b);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart
                                             << "] ixor: " << a << " ^ " << b << "\\n";
                    break;
                }

                // ── 0x60: iadd (+) ───────────────────────────────────────────
                case 0x60: {
                    int32_t b = stack.popInt();
                    int32_t a = stack.popInt();
                    int32_t result = a + b;
                    stack.pushInt(result);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] iadd: "
                                             << a << " + " << b << " = " << result
                                             << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x64: isub (-) ───────────────────────────────────────────
                case 0x64: {
                    int32_t b = stack.popInt();
                    int32_t a = stack.popInt();
                    int32_t result = a - b;
                    stack.pushInt(result);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] isub: "
                                             << a << " - " << b << " = " << result
                                             << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x68: imul (*) ───────────────────────────────────────────
                case 0x68: {
                    int32_t b = stack.popInt();
                    int32_t a = stack.popInt();
                    int32_t result = a * b;
                    stack.pushInt(result);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] imul: "
                                             << a << " * " << b << " = " << result
                                             << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x6C: idiv (/) ───────────────────────────────────────────
                case 0x6C: {
                    int32_t b = stack.popInt();
                    int32_t a = stack.popInt();

                    // Safe Division-by-Zero Handling per JVM Specification
                    if (b == 0) {
                        hasError_ = true;
                        errorMessage_ = "java.lang.ArithmeticException: / by zero";
                        programOutput_ << "Exception in thread \"main\" " << errorMessage_ << "\n\tat "
                                       << loader_.className << "." << method.name << "(Unknown Source)\n";
                        executionLog_ << "  [PC " << std::setw(3) << instrStart << "] idiv [ERROR]: Division by zero!\n";
                        return false;
                    }

                    // Handle x86 INT32_MIN / -1 overflow safely
                    int32_t result;
                    if (a == INT32_MIN && b == -1) {
                        result = INT32_MIN;
                    } else {
                        result = a / b;
                    }

                    stack.pushInt(result);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] idiv: "
                                             << a << " / " << b << " = " << result
                                             << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x70: irem (%) ───────────────────────────────────────────
                case 0x70: {
                    int32_t b = stack.popInt();
                    int32_t a = stack.popInt();

                    // Safe Modulus-by-Zero Handling per JVM Specification
                    if (b == 0) {
                        hasError_ = true;
                        errorMessage_ = "java.lang.ArithmeticException: / by zero";
                        programOutput_ << "Exception in thread \"main\" " << errorMessage_ << "\n\tat "
                                       << loader_.className << "." << method.name << "(Unknown Source)\n";
                        executionLog_ << "  [PC " << std::setw(3) << instrStart << "] irem [ERROR]: Modulus by zero!\n";
                        return false;
                    }

                    int32_t result;
                    if (b == -1) {
                        result = 0;
                    } else {
                        result = a % b;
                    }

                    stack.pushInt(result);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] irem: "
                                             << a << " % " << b << " = " << result
                                             << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x96: fcmpg ─────────────────────────────────────────────
                case 0x96: {
                    float b = stack.popFloat();
                    float a = stack.popFloat();
                    int32_t result;
                    if (std::isnan(a) || std::isnan(b)) result = 1;
                    else if (a > b) result = 1;
                    else if (a < b) result = -1;
                    else result = 0;
                    stack.pushInt(result);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart
                                             << "] fcmpg: " << a << " vs " << b
                                             << " -> " << result << "\\n";
                    break;
                }

                // ── 0x74: ineg (unary -) ─────────────────────────────────────
                case 0x74: {
                    int32_t a = stack.popInt();
                    int32_t result = -a;
                    stack.pushInt(result);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] ineg: -"
                                             << a << " = " << result
                                             << " | Stack: " << stack.dump() << "\n";
                    break;
                }

                // ── 0x84: iinc <index> <const> ───────────────────────────────
                case 0x84: {
                    if (pc + 1 >= code.size()) throw std::runtime_error("Truncated iinc instruction.");
                    uint8_t idx = code[pc++];
                    int8_t c = static_cast<int8_t>(code[pc++]);
                    int32_t current = locals.getInt(idx);
                    locals.setInt(idx, current + c);
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] iinc local[" << (int)idx
                                             << "] by " << (int)c << " (now " << (current + c) << ")\n";
                    break;
                }

                // ── Float Arithmetic (0x62, 0x66, 0x6A, 0x6E, 0x72, 0x76) ────
                case 0x62: { float b = stack.popFloat(); float a = stack.popFloat(); stack.pushFloat(a + b); break; }
                case 0x66: { float b = stack.popFloat(); float a = stack.popFloat(); stack.pushFloat(a - b); break; }
                case 0x6A: { float b = stack.popFloat(); float a = stack.popFloat(); stack.pushFloat(a * b); break; }
                case 0x6E: { float b = stack.popFloat(); float a = stack.popFloat(); stack.pushFloat(a / b); break; }
                case 0x72: { float b = stack.popFloat(); float a = stack.popFloat(); stack.pushFloat((b != 0.0f) ? std::fmod(a, b) : 0.0f); break; }
                case 0x76: { float a = stack.popFloat(); stack.pushFloat(-a); break; }
                case 0x86: { int32_t a = stack.popInt(); stack.pushFloat(static_cast<float>(a)); break; }
                case 0x8B: { float a = stack.popFloat(); stack.pushInt(static_cast<int32_t>(a)); break; }

                // ── Branching / Control Flow (0xA7, 0x99..0x9E, 0x9F..0xA4) ──
                case 0xA7: { // goto <branchoffset16>
                    if (pc + 1 >= code.size()) throw std::runtime_error("Truncated goto instruction.");
                    int16_t off = static_cast<int16_t>((code[pc] << 8) | code[pc + 1]);
                    pc = instrStart + off;
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] goto " << pc << "\n";
                    break;
                }
                case 0x99: case 0x9A: case 0x9B: case 0x9C: case 0x9D: case 0x9E: { // if<cond>
                    int16_t off = static_cast<int16_t>((code[pc] << 8) | code[pc + 1]);
                    pc += 2;
                    int32_t val = stack.popInt();
                    bool cond = false;
                    if (opcode == 0x99) cond = (val == 0);
                    else if (opcode == 0x9A) cond = (val != 0);
                    else if (opcode == 0x9B) cond = (val < 0);
                    else if (opcode == 0x9C) cond = (val >= 0);
                    else if (opcode == 0x9D) cond = (val > 0);
                    else if (opcode == 0x9E) cond = (val <= 0);
                    if (cond) pc = instrStart + off;
                    break;
                }
                case 0x9F: case 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4: { // if_icmp<cond>
                    int16_t off = static_cast<int16_t>((code[pc] << 8) | code[pc + 1]);
                    pc += 2;
                    int32_t b = stack.popInt();
                    int32_t a = stack.popInt();
                    bool cond = false;
                    if (opcode == 0x9F) cond = (a == b);
                    else if (opcode == 0xA0) cond = (a != b);
                    else if (opcode == 0xA1) cond = (a < b);
                    else if (opcode == 0xA2) cond = (a >= b);
                    else if (opcode == 0xA3) cond = (a > b);
                    else if (opcode == 0xA4) cond = (a <= b);
                    if (cond) pc = instrStart + off;
                    break;
                }

                // ── Component E: Output Handling & Field / Method Invocations ─

                // ── 0xB2: getstatic (System.out) ─────────────────────────────
                case 0xB2: {
                    if (pc + 1 >= code.size()) throw std::runtime_error("Truncated getstatic instruction.");
                    uint16_t index = (code[pc] << 8) | code[pc + 1];
                    pc += 2;

                    if (index >= loader_.constantPool.size() || loader_.constantPool[index].tag != 9) {
                        throw std::runtime_error("Invalid getstatic fieldref index: " + std::to_string(index));
                    }

                    const CPEntry& field = loader_.constantPool[index];
                    std::string owner = loader_.getClassName(field.a);

                    if (field.b >= loader_.constantPool.size() || loader_.constantPool[field.b].tag != 12) {
                        throw std::runtime_error("Invalid NameAndType index for field.");
                    }
                    const CPEntry& nt = loader_.constantPool[field.b];
                    std::string fieldName = loader_.getUtf8(nt.a);

                    if (owner == "java/lang/System" && fieldName == "out") {
                        stack.pushRef("java/lang/System.out");
                        if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart
                                                 << "] getstatic System.out | Stack: " << stack.dump() << "\n";
                    } else {
                        stack.pushRef(owner + "." + fieldName);
                    }
                    break;
                }

                // ── 0xB6: invokevirtual (PrintStream.println / print) ──────────
                case 0xB6: {
                    if (pc + 1 >= code.size()) throw std::runtime_error("Truncated invokevirtual instruction.");
                    uint16_t index = (code[pc] << 8) | code[pc + 1];
                    pc += 2;

                    if (index >= loader_.constantPool.size() || loader_.constantPool[index].tag != 10) {
                        throw std::runtime_error("Invalid invokevirtual methodref index: " + std::to_string(index));
                    }

                    const CPEntry& mref = loader_.constantPool[index];
                    std::string owner = loader_.getClassName(mref.a);

                    if (mref.b >= loader_.constantPool.size() || loader_.constantPool[mref.b].tag != 12) {
                        throw std::runtime_error("Invalid NameAndType index for method.");
                    }
                    const CPEntry& nt = loader_.constantPool[mref.b];
                    std::string methodName = loader_.getUtf8(nt.a);
                    std::string descriptor = loader_.getUtf8(nt.b);

                    if (owner == "java/io/PrintStream" &&
                        (methodName == "println" || methodName == "print")) {

                        bool isPrintln = (methodName == "println");
                        std::string outText;

                        if (descriptor == "()V") {
                            outText = "";
                        } else {
                            VMValue arg = stack.pop();
                            if (descriptor == "(I)V") {
                                outText = std::to_string(arg.intVal);
                            } else if (descriptor == "(F)V") {
                                std::ostringstream ss;
                                ss << arg.floatVal;
                                outText = ss.str();
                            } else if (descriptor == "(Z)V") {
                                outText = (arg.intVal != 0) ? "true" : "false";
                            } else if (descriptor == "(C)V") {
                                outText = std::string(1, static_cast<char>(arg.intVal));
                            } else if (descriptor == "(Ljava/lang/String;)V") {
                                outText = arg.strVal;
                            } else {
                                outText = (arg.type == ValueType::INTEGER) ? std::to_string(arg.intVal) : arg.strVal;
                            }
                        }

                        // Pop receiver (System.out)
                        if (!stack.empty()) {
                            stack.pop();
                        }

                        if (isPrintln) {
                            programOutput_ << outText << "\n";
                        } else {
                            programOutput_ << outText;
                        }

                        if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart
                                                 << "] invokevirtual " << methodName << "(" << outText << ")\n"
                                                 << "     >>> STDOUT: " << outText << (isPrintln ? "\n" : "");
                    } else {
                        // Other virtual calls: pop receiver and dummy return
                        if (!stack.empty()) stack.pop();
                    }
                    break;
                }

                // ── 0xB7: invokespecial (Object.<init>) ──────────────────────
                case 0xB7: {
                    if (pc + 1 >= code.size()) throw std::runtime_error("Truncated invokespecial instruction.");
                    pc += 2;
                    if (!stack.empty()) stack.pop(); // pop receiver
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] invokespecial (no-op constructor)\n";
                    break;
                }

                // ── 0xB8: invokestatic ───────────────────────────────────────
                case 0xB8: {
                    if (pc + 1 >= code.size()) throw std::runtime_error("Truncated invokestatic instruction.");
                    pc += 2;
                    // For arithmetic evaluator, static calls can be resolved or no-op
                    break;
                }

                // ── 0xB1: return (void return) ───────────────────────────────
                case 0xB1: {
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] return\n";
                    executionLog_ << "================================================================================\n";
                    executionLog_ << "  [+] Mini JVM: Method '" << method.name << "' executed successfully.\n";
                    executionLog_ << "================================================================================\n";
                    return true;
                }

                // ── 0xAC, 0xAE, 0xB0: ireturn, freturn, areturn ──────────────
                case 0xAC: {
                    int32_t ret = stack.popInt();
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] ireturn " << ret << "\n";
                    return true;
                }
                case 0xAE: {
                    float ret = stack.popFloat();
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] freturn " << ret << "\n";
                    return true;
                }
                case 0xB0: {
                    VMValue ret = stack.pop();
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] areturn " << ret.toString() << "\n";
                    return true;
                }

                // ── 0xBF: athrow ─────────────────────────────────────────────
                case 0xBF: {
                    if (trace) executionLog_ << "  [PC " << std::setw(3) << instrStart << "] athrow\n";
                    hasError_ = true;
                    errorMessage_ = "java.lang.Throwable thrown";
                    return false;
                }

                // ── Unsupported Opcode ───────────────────────────────────────
                default: {
                    std::ostringstream ss;
                    ss << "Unsupported opcode: 0x" << std::hex << std::uppercase << (int)opcode
                       << " (" << std::dec << (int)opcode << ") at bytecode offset " << (pc - 1);
                    hasError_ = true;
                    errorMessage_ = ss.str();
                    executionLog_ << "  [!] Execution Error: " << errorMessage_ << "\n";
                    return false;
                }
            }
        }
    } catch (const std::exception& e) {
        hasError_ = true;
        errorMessage_ = e.what();
        executionLog_ << "  [!] Runtime Exception: " << errorMessage_ << "\n";
        programOutput_ << "Exception in thread \"main\" " << errorMessage_ << "\n";
        return false;
    }

    return true;
}

} // namespace minijvm

// ── Standalone Mini JVM CLI (Optional Executable) ────────────────────────────
#ifdef MINI_JVM_STANDALONE

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "============================================================\n";
        std::cout << "                 MINI JAVA VIRTUAL MACHINE                  \n";
        std::cout << "          Lightweight Arithmetic Bytecode Interpreter       \n";
        std::cout << "============================================================\n";
        std::cout << "Usage: mini_jvm.exe <class-file> [options]\n";
        std::cout << "Options:\n";
        std::cout << "  --trace       Display step-by-step operand stack & PC trace\n";
        std::cout << "  --quiet       Print only program stdout output\n";
        return 1;
    }

    std::string classFile = argv[1];
    bool trace = false;
    bool quiet = false;

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--trace" || arg == "-t") trace = true;
        else if (arg == "--quiet" || arg == "-q") quiet = true;
    }

    minijvm::MiniJVM vm;
    if (!vm.loadClass(classFile)) {
        std::cerr << "[Mini JVM] Failed to load class file: " << classFile << "\n";
        return 1;
    }

    if (!quiet) {
        std::cout << "\n============================================================\n";
        std::cout << "  Mini JVM: Loaded class " << vm.getLoader().className << "\n";
        std::cout << "  Major version: " << vm.getLoader().majorVersion
                  << " | Minor: " << vm.getLoader().minorVersion << "\n";
        std::cout << "  Methods found: " << vm.getLoader().methods.size() << "\n";
        std::cout << "============================================================\n\n";
    }

    bool ok = vm.execute("main", trace);

    if (trace || !quiet) {
        std::cout << vm.getExecutionLog();
    }

    std::string out = vm.getProgramOutput();
    if (!out.empty()) {
        if (!quiet) std::cout << "\n--- PROGRAM OUTPUT ---\n";
        std::cout << out;
        if (!quiet) std::cout << "----------------------\n";
    }

    if (!ok) {
        std::cerr << "[Mini JVM] Execution failed: " << vm.getErrorMessage() << "\n";
        return 1;
    }

    return 0;
}

#endif
