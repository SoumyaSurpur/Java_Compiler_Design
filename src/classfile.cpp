#include "classfile.h"
#include <fstream>
#include <stdexcept>
#include <cstring>
#include <sstream>
#include <iomanip>
#include <iostream>

// ─────────────────────────────────────────────────────────────────────────────
ClassFileWriter::ClassFileWriter(const std::string& className, const std::string& superClassName)
    : className_(className), superClassName_(superClassName)
{
    // slot 0 is unused in JVM constant pool (pool is 1-indexed)
    cp_.push_back({}); // index 0 placeholder
}

void ClassFileWriter::writeU1(std::vector<uint8_t>& out, uint8_t v) {
    out.push_back(v);
}
void ClassFileWriter::writeU2(std::vector<uint8_t>& out, uint16_t v) {
    out.push_back((v >> 8) & 0xFF);
    out.push_back(v & 0xFF);
}
void ClassFileWriter::writeU4(std::vector<uint8_t>& out, uint32_t v) {
    out.push_back((v>>24)&0xFF); out.push_back((v>>16)&0xFF);
    out.push_back((v>>8)&0xFF);  out.push_back(v&0xFF);
}

// ─────────────────────────────────────────────────────────────────────────────
uint16_t ClassFileWriter::addUtf8(const std::string& s) {
    auto it = utf8Cache_.find(s);
    if (it != utf8Cache_.end()) return it->second;
    CPEntry e; e.tag = 1; e.utf8 = s;
    cp_.push_back(e);
    uint16_t idx = (uint16_t)(cp_.size() - 1);
    utf8Cache_[s] = idx;
    return idx;
}

uint16_t ClassFileWriter::addInteger(int32_t v) {
    auto it = intCache_.find(v);
    if (it != intCache_.end()) return it->second;
    CPEntry e; e.tag = 3; e.ival = v;
    cp_.push_back(e);
    uint16_t idx = (uint16_t)(cp_.size() - 1);
    intCache_[v] = idx;
    return idx;
}

uint16_t ClassFileWriter::addFloat(float v) {
    CPEntry e; e.tag = 4; e.fval = v;
    cp_.push_back(e);
    return (uint16_t)(cp_.size() - 1);
}

uint16_t ClassFileWriter::addClass(const std::string& name) {
    std::string key = "Class:" + name;
    auto it = utf8Cache_.find(key);
    if (it != utf8Cache_.end()) return it->second;

    uint16_t nameIdx = addUtf8(name);
    CPEntry e; e.tag = 7; e.nameIndex = nameIdx;
    cp_.push_back(e);
    uint16_t idx = (uint16_t)(cp_.size() - 1);
    utf8Cache_[key] = idx;
    return idx;
}

uint16_t ClassFileWriter::addString(const std::string& s) {
    std::string key = "String:" + s;
    auto it = utf8Cache_.find(key);
    if (it != utf8Cache_.end()) return it->second;

    uint16_t strIdx = addUtf8(s);
    CPEntry e; e.tag = 8; e.nameIndex = strIdx;
    cp_.push_back(e);
    uint16_t idx = (uint16_t)(cp_.size() - 1);
    utf8Cache_[key] = idx;
    return idx;
}

uint16_t ClassFileWriter::addNameAndType(const std::string& name, const std::string& desc) {
    std::string key = "NT:" + name + ":" + desc;
    auto it = utf8Cache_.find(key);
    if (it != utf8Cache_.end()) return it->second;

    uint16_t ni = addUtf8(name);
    uint16_t di = addUtf8(desc);
    CPEntry e; e.tag = 12; e.ntNameIndex = ni; e.ntDescIndex = di;
    cp_.push_back(e);
    uint16_t idx = (uint16_t)(cp_.size() - 1);
    utf8Cache_[key] = idx;
    return idx;
}

uint16_t ClassFileWriter::addFieldref(const std::string& cls, const std::string& name, const std::string& desc) {
    std::string key = "Fref:" + cls + "." + name + ":" + desc;
    auto it = utf8Cache_.find(key);
    if (it != utf8Cache_.end()) return it->second;

    uint16_t ci  = addClass(cls);
    uint16_t nti = addNameAndType(name, desc);
    CPEntry e; e.tag = 9; e.classIndex = ci; e.nameAndTypeIndex = nti;
    cp_.push_back(e);
    uint16_t idx = (uint16_t)(cp_.size() - 1);
    utf8Cache_[key] = idx;
    return idx;
}

uint16_t ClassFileWriter::addMethodref(const std::string& cls, const std::string& name, const std::string& desc) {
    std::string key = "Mref:" + cls + "." + name + ":" + desc;
    auto it = utf8Cache_.find(key);
    if (it != utf8Cache_.end()) return it->second;

    uint16_t ci  = addClass(cls);
    uint16_t nti = addNameAndType(name, desc);
    CPEntry e; e.tag = 10; e.classIndex = ci; e.nameAndTypeIndex = nti;
    cp_.push_back(e);
    uint16_t idx = (uint16_t)(cp_.size() - 1);
    utf8Cache_[key] = idx;
    return idx;
}

void ClassFileWriter::addField(FieldInfo fi) { fields_.push_back(fi); }
void ClassFileWriter::addMethod(MethodInfo mi) { methods_.push_back(mi); }

// ─────────────────────────────────────────────────────────────────────────────
// Write CP to byte buffer
// ─────────────────────────────────────────────────────────────────────────────
void ClassFileWriter::writeCP(std::vector<uint8_t>& out) {
    // count = actual entries (skip placeholder at 0)
    writeU2(out, (uint16_t)cp_.size());  // includes index 0 placeholder → count = size

    for (size_t i = 1; i < cp_.size(); ++i) {
        auto& e = cp_[i];
        writeU1(out, e.tag);
        switch (e.tag) {
            case 1: { // Utf8
                writeU2(out, (uint16_t)e.utf8.size());
                for (char c : e.utf8) writeU1(out, (uint8_t)c);
                break;
            }
            case 3: { // Integer
                uint32_t v;
                memcpy(&v, &e.ival, 4);
                writeU4(out, v);
                break;
            }
            case 4: { // Float
                uint32_t v;
                memcpy(&v, &e.fval, 4);
                writeU4(out, v);
                break;
            }
            case 7: writeU2(out, e.nameIndex); break;  // Class
            case 8: writeU2(out, e.nameIndex); break;  // String
            case 9:  // Fieldref
            case 10: // Methodref
            case 11: // InterfaceMethodref
                writeU2(out, e.classIndex);
                writeU2(out, e.nameAndTypeIndex);
                break;
            case 12: // NameAndType
                writeU2(out, e.ntNameIndex);
                writeU2(out, e.ntDescIndex);
                break;
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Write a single method (with Code attribute)
// ─────────────────────────────────────────────────────────────────────────────
void ClassFileWriter::writeMethod(std::vector<uint8_t>& out, const MethodInfo& m) {
    writeU2(out, m.accessFlags);
    writeU2(out, addUtf8(m.name));
    writeU2(out, addUtf8(m.descriptor));

    // 1 attribute: Code
    if (m.rawCode.empty()) {
        writeU2(out, 0); // no attributes
        return;
    }
    writeU2(out, 1);
    writeU2(out, addUtf8("Code"));

    // Build Code attribute body
    std::vector<uint8_t> codeAttr;
    writeU2(codeAttr, (uint16_t)m.maxStack);
    writeU2(codeAttr, (uint16_t)m.maxLocals);
    writeU4(codeAttr, (uint32_t)m.rawCode.size());
    for (auto b : m.rawCode) codeAttr.push_back(b);
    writeU2(codeAttr, 0); // exception table length = 0
    writeU2(codeAttr, 0); // attributes count = 0

    writeU4(out, (uint32_t)codeAttr.size());
    for (auto b : codeAttr) out.push_back(b);
}

// ─────────────────────────────────────────────────────────────────────────────
// Top-level write
// ─────────────────────────────────────────────────────────────────────────────
bool ClassFileWriter::write(const std::string& path) {
    // Pre-populate CP for required attribute names
    addUtf8("Code");
    addUtf8("<init>");
    addClass(className_);
    addClass(superClassName_);

    // Pass 1: serialize fields + methods into temp buffers so all CP entries get populated
    std::vector<uint8_t> fieldsBuf;
    writeU2(fieldsBuf, (uint16_t)fields_.size());
    for (auto& f : fields_) {
        writeU2(fieldsBuf, f.accessFlags);
        writeU2(fieldsBuf, addUtf8(f.name));
        writeU2(fieldsBuf, addUtf8(f.descriptor));
        writeU2(fieldsBuf, 0);
    }
    std::vector<uint8_t> methodsBuf;
    writeU2(methodsBuf, (uint16_t)methods_.size());
    for (auto& m : methods_) writeMethod(methodsBuf, m);

    // Pass 2: Build final output with fully-populated CP
    std::vector<uint8_t> out;
    writeU4(out, 0xCAFEBABE);
    writeU2(out, 0);   // minor version
    writeU2(out, 50);  // major version = Java 6 (no StackMapTable needed)
    writeCP(out);
    writeU2(out, 0x0021); // ACC_PUBLIC | ACC_SUPER
    writeU2(out, addClass(className_));
    writeU2(out, addClass(superClassName_));
    writeU2(out, 0); // interfaces count
    for (auto b : fieldsBuf)  out.push_back(b);
    for (auto b : methodsBuf) out.push_back(b);
    writeU2(out, 0); // class attributes count

    std::ofstream ofs(path, std::ios::binary);
    if (!ofs) return false;
    ofs.write((char*)out.data(), out.size());
    return true;
}


// ─────────────────────────────────────────────────────────────────────────────
// Disassembly (simplified javap-style output for dump)
// ─────────────────────────────────────────────────────────────────────────────
static std::string opcodeName(uint8_t op) {
    switch(op) {
        case 0x00: return "nop";
        case 0x01: return "aconst_null";
        case 0x02: return "iconst_m1";
        case 0x03: return "iconst_0";
        case 0x04: return "iconst_1";
        case 0x05: return "iconst_2";
        case 0x06: return "iconst_3";
        case 0x07: return "iconst_4";
        case 0x08: return "iconst_5";
        case 0x0b: return "fconst_0";
        case 0x0c: return "fconst_1";
        case 0x0d: return "fconst_2";
        case 0x10: return "bipush";
        case 0x11: return "sipush";
        case 0x12: return "ldc";
        case 0x13: return "ldc_w";
        case 0x15: return "iload";
        case 0x17: return "fload";
        case 0x19: return "aload";
        case 0x1a: return "iload_0";
        case 0x1b: return "iload_1";
        case 0x1c: return "iload_2";
        case 0x1d: return "iload_3";
        case 0x22: return "fload_0";
        case 0x23: return "fload_1";
        case 0x24: return "fload_2";
        case 0x25: return "fload_3";
        case 0x2a: return "aload_0";
        case 0x2b: return "aload_1";
        case 0x2c: return "aload_2";
        case 0x2d: return "aload_3";
        case 0x2e: return "iaload";
        case 0x30: return "faload";
        case 0x32: return "aaload";
        case 0x36: return "istore";
        case 0x38: return "fstore";
        case 0x3a: return "astore";
        case 0x3b: return "istore_0";
        case 0x3c: return "istore_1";
        case 0x3d: return "istore_2";
        case 0x3e: return "istore_3";
        case 0x43: return "fstore_0";
        case 0x44: return "fstore_1";
        case 0x45: return "fstore_2";
        case 0x46: return "fstore_3";
        case 0x4b: return "astore_0";
        case 0x4c: return "astore_1";
        case 0x4d: return "astore_2";
        case 0x4e: return "astore_3";
        case 0x4f: return "iastore";
        case 0x51: return "fastore";
        case 0x53: return "aastore";
        case 0x57: return "pop";
        case 0x59: return "dup";
        case 0x60: return "iadd";
        case 0x61: return "ladd";
        case 0x62: return "fadd";
        case 0x64: return "isub";
        case 0x66: return "fsub";
        case 0x68: return "imul";
        case 0x6a: return "fmul";
        case 0x6c: return "idiv";
        case 0x6e: return "fdiv";
        case 0x70: return "irem";
        case 0x74: return "ineg";
        case 0x78: return "ishl";
        case 0x84: return "iinc";
        case 0x85: return "i2f";
        case 0x87: return "i2d";
        case 0x8b: return "f2i";
        case 0x91: return "i2b";
        case 0x92: return "i2c";
        case 0x9f: return "if_icmpeq";
        case 0xa0: return "if_icmpne";
        case 0xa1: return "if_icmplt";
        case 0xa2: return "if_icmpge";
        case 0xa3: return "if_icmpgt";
        case 0xa4: return "if_icmple";
        case 0x94: return "lcmp";
        case 0x95: return "fcmpl";
        case 0x96: return "fcmpg";
        case 0x99: return "ifeq";
        case 0x9a: return "ifne";
        case 0x9b: return "iflt";
        case 0x9c: return "ifge";
        case 0x9d: return "ifgt";
        case 0x9e: return "ifle";
        case 0xa7: return "goto";
        case 0xac: return "ireturn";
        case 0xae: return "freturn";
        case 0xb0: return "areturn";
        case 0xb1: return "return";
        case 0xb2: return "getstatic";
        case 0xb3: return "putstatic";
        case 0xb4: return "getfield";
        case 0xb5: return "putfield";
        case 0xb6: return "invokevirtual";
        case 0xb7: return "invokespecial";
        case 0xb8: return "invokestatic";
        case 0xbb: return "new";
        case 0xbc: return "newarray";
        case 0xbd: return "anewarray";
        case 0xbe: return "arraylength";
        case 0xbf: return "athrow";
        case 0xc0: return "checkcast";
        case 0xc1: return "instanceof";
        default: { std::ostringstream s; s << "0x" << std::hex << (int)op; return s.str(); }
    }
}

void ClassFileWriter::disassemble(std::ostream& out) const {
    out << "=== JVM Bytecode Disassembly ===\n";
    out << "class " << className_ << " extends " << superClassName_ << "\n";
    out << "Constant Pool (" << (cp_.size()-1) << " entries):\n";
    for (size_t i = 1; i < cp_.size(); ++i) {
        auto& e = cp_[i];
        out << "  #" << i << " = ";
        switch(e.tag) {
            case 1:  out << "Utf8 \"" << e.utf8 << "\""; break;
            case 3:  out << "Integer " << e.ival; break;
            case 4:  out << "Float " << e.fval; break;
            case 7:  out << "Class #" << e.nameIndex; break;
            case 8:  out << "String #" << e.nameIndex; break;
            case 9:  out << "Fieldref #" << e.classIndex << ".#" << e.nameAndTypeIndex; break;
            case 10: out << "Methodref #" << e.classIndex << ".#" << e.nameAndTypeIndex; break;
            case 12: out << "NameAndType #" << e.ntNameIndex << ":#" << e.ntDescIndex; break;
            default: out << "Unknown tag " << (int)e.tag;
        }
        out << "\n";
    }
    out << "\nMethods:\n";
    for (auto& m : methods_) {
        out << "  " << m.name << " : " << m.descriptor << "\n";
        out << "  Code:\n";
        const auto& code = m.rawCode;
        size_t pc = 0;
        while (pc < code.size()) {
            uint8_t op = code[pc];
            out << "    " << std::setw(4) << pc << ": " << opcodeName(op);
            // Determine operand widths for common opcodes
            size_t operandBytes = 0;
            switch(op) {
                case 0x10: case 0x12: case 0x15: case 0x17: case 0x19:
                case 0x36: case 0x38: case 0x3a: case 0xbc:
                    operandBytes = 1; break;
                case 0x11: case 0x13: case 0x84:
                    operandBytes = 2; break;
                case 0x9f: case 0xa0: case 0xa1: case 0xa2: case 0xa3: case 0xa4:
                case 0x99: case 0x9a: case 0x9b: case 0x9c: case 0x9d: case 0x9e:
                case 0xa7: case 0xb2: case 0xb3: case 0xb4: case 0xb5:
                case 0xb6: case 0xb7: case 0xb8: case 0xbb: case 0xbd:
                case 0xc0: case 0xc1:
                    operandBytes = 2; break;
                default: operandBytes = 0;
            }
            for (size_t j = 1; j <= operandBytes && pc+j < code.size(); ++j) {
                out << " " << (int)code[pc+j];
            }
            out << "\n";
            pc += 1 + operandBytes;
        }
    }
}
