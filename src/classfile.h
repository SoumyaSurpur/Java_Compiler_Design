#pragma once
#ifndef CLASSFILE_H
#define CLASSFILE_H

/*
 * classfile.h
 * Writes a valid JVM Class File (Java 8, major version 52).
 *
 * We generate a subset of the Class File format sufficient to run
 * simple Java programs: a single class with a static main method
 * plus helper static methods. We use the invokestatic/invokevirtual
 * instruction set.
 *
 * Constant Pool tags (per JVM spec §4.4):
 *   1  = Utf8
 *   3  = Integer
 *   4  = Float
 *   7  = Class
 *   8  = String
 *   9  = Fieldref
 *   10 = Methodref
 *   11 = InterfaceMethodref
 *   12 = NameAndType
 */

#include <cstdint>
#include <string>
#include <vector>
#include <ostream>
#include <fstream>
#include <map>
#include <functional>

// ─────────────────────────────────────────────────────────────────────────────
// Constant pool entry
// ─────────────────────────────────────────────────────────────────────────────
struct CPEntry {
    uint8_t tag;
    // CONSTANT_Utf8
    std::string utf8;
    // CONSTANT_Integer
    int32_t ival;
    // CONSTANT_Float
    float fval;
    // CONSTANT_Class, CONSTANT_String
    uint16_t nameIndex;
    // CONSTANT_Fieldref, CONSTANT_Methodref, CONSTANT_InterfaceMethodref
    uint16_t classIndex;
    uint16_t nameAndTypeIndex;
    // CONSTANT_NameAndType
    uint16_t ntNameIndex;
    uint16_t ntDescIndex;
};

// ─────────────────────────────────────────────────────────────────────────────
// JVM bytecode builder for a single method
// ─────────────────────────────────────────────────────────────────────────────
struct BytecodeBuilder {
    std::vector<uint8_t> code;
    int maxStack = 0;
    int maxLocals = 0;
    int stackDepth = 0;

    void u1(uint8_t v)  { code.push_back(v); }
    void u2(uint16_t v) { code.push_back((v >> 8) & 0xFF); code.push_back(v & 0xFF); }
    void u4(uint32_t v) { code.push_back((v>>24)&0xFF); code.push_back((v>>16)&0xFF);
                          code.push_back((v>>8)&0xFF); code.push_back(v&0xFF); }

    void push(int n = 1) { stackDepth += n; if (stackDepth > maxStack) maxStack = stackDepth; }
    void pop(int n = 1)  { stackDepth -= n; }

    // Returns offset of placeholder for branch patching
    int currentOffset() const { return (int)code.size(); }

    // Write placeholder u2 and return its offset for later patching
    int placeholder2() {
        int pos = (int)code.size();
        u2(0); return pos;
    }

    void patch2(int pos, uint16_t val) {
        code[pos]   = (val >> 8) & 0xFF;
        code[pos+1] = val & 0xFF;
    }

    // Patch a relative jump offset (branch - instruction start)
    void patchBranch(int instrStart, int pos) {
        int offset = (int)code.size() - instrStart;
        patch2(pos, (uint16_t)offset);
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Method info (for writing)
// ─────────────────────────────────────────────────────────────────────────────
struct MethodInfo {
    uint16_t accessFlags;
    std::string name;
    std::string descriptor;
    BytecodeBuilder code;
    std::vector<uint8_t> rawCode;  // final serialized Code attribute
    int maxStack  = 8;
    int maxLocals = 8;
};

// ─────────────────────────────────────────────────────────────────────────────
// Field info
// ─────────────────────────────────────────────────────────────────────────────
struct FieldInfo {
    uint16_t accessFlags;
    std::string name;
    std::string descriptor;
};

// ─────────────────────────────────────────────────────────────────────────────
// ClassFile writer
// ─────────────────────────────────────────────────────────────────────────────
class ClassFileWriter {
public:
    ClassFileWriter(const std::string& className, const std::string& superClassName = "java/lang/Object");

    // Constant pool helpers
    uint16_t addUtf8(const std::string& s);
    uint16_t addInteger(int32_t v);
    uint16_t addFloat(float v);
    uint16_t addClass(const std::string& name);
    uint16_t addString(const std::string& s);
    uint16_t addNameAndType(const std::string& name, const std::string& desc);
    uint16_t addFieldref(const std::string& cls, const std::string& name, const std::string& desc);
    uint16_t addMethodref(const std::string& cls, const std::string& name, const std::string& desc);

    // Add field
    void addField(FieldInfo fi);
    // Add method
    void addMethod(MethodInfo mi);

    // Write .class file to path
    bool write(const std::string& path);

    // Dump bytecode disassembly to stream (simplified javap-style)
    void disassemble(std::ostream& out) const;

private:
    std::string className_;
    std::string superClassName_;
    std::vector<CPEntry>   cp_;     // 1-indexed: cp_[0] unused
    std::vector<FieldInfo> fields_;
    std::vector<MethodInfo> methods_;

    // Cache for dedup
    std::map<std::string, uint16_t> utf8Cache_;
    std::map<int32_t, uint16_t>     intCache_;

    void writeU1(std::vector<uint8_t>& out, uint8_t v);
    void writeU2(std::vector<uint8_t>& out, uint16_t v);
    void writeU4(std::vector<uint8_t>& out, uint32_t v);
    void writeCP(std::vector<uint8_t>& out);
    void writeMethod(std::vector<uint8_t>& out, const MethodInfo& m);

    std::string descriptorFor(const std::string& jvmType);
};

#endif // CLASSFILE_H
