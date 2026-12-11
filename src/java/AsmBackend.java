import org.objectweb.asm.ClassWriter;
import org.objectweb.asm.Label;
import org.objectweb.asm.MethodVisitor;
import org.objectweb.asm.Opcodes;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Deque;
import java.util.HashMap;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;

/**
 * AsmBackend - Phase 6 of the CS COMPILER.
 *
 * The C++ front end exports the OPTIMIZED three-address IR as JSON:
 *
 *     output/&lt;name&gt;/&lt;name&gt;.opt.tir
 *
 * This backend reads that IR operation stream (ASSIGN, ADD, GOTO, IF_FALSE,
 * ARR_LOAD, CALL, ...) and lowers each operation to JVM instructions with the
 * ASM library.  It does not walk a source-level AST.
 *
 * Usage:
 *     java -cp "tools/asm_backend;lib/asm.jar" AsmBackend &lt;input.opt.tir&gt; &lt;outDir&gt;
 */
public class AsmBackend {

    public static void main(String[] args) throws Exception {
        if (args.length < 2) {
            System.err.println("Usage: AsmBackend <input.opt.tir> <output-directory>");
            System.exit(2);
        }

        String inputPath = args[0];
        String outDir = args[1];

        String text = new String(Files.readAllBytes(Paths.get(inputPath)), StandardCharsets.UTF_8);
        Object root = new Json(text).parseDocument();
        Model model = Model.from(root);

        File dir = new File(outDir);
        if (!dir.exists() && !dir.mkdirs()) {
            System.err.println("[ASM] Cannot create output directory: " + outDir);
            System.exit(1);
        }

        for (ClassInfo ci : model.classes) {
            Emitter emitter = new Emitter(ci, model);
            byte[] bytes = emitter.build();
            File out = new File(dir, ci.name + ".class");
            Files.write(out.toPath(), bytes);
            System.out.println("[ASM] " + ci.name + ".class written");
        }

        System.out.println("[ASM] Backend finished: " + model.classes.size() + " class file(s) generated");
    }
}

// -----------------------------------------------------------------------------
// Minimal JSON parser (objects, arrays, strings, numbers, booleans, null)
// -----------------------------------------------------------------------------
class Json {

    private final String src;
    private int pos = 0;

    Json(String src) {
        this.src = src;
    }

    Object parseDocument() {
        skipWs();
        Object value = parseValue();
        skipWs();
        if (pos != src.length()) {
            throw error("trailing characters");
        }
        return value;
    }

    private RuntimeException error(String msg) {
        return new RuntimeException("JSON error at offset " + pos + ": " + msg);
    }

    private void skipWs() {
        while (pos < src.length() && Character.isWhitespace(src.charAt(pos))) {
            pos++;
        }
    }

    private Object parseValue() {
        skipWs();
        if (pos >= src.length()) {
            throw error("unexpected end of input");
        }
        char c = src.charAt(pos);
        switch (c) {
            case '{': return parseObject();
            case '[': return parseArray();
            case '"': return parseString();
            case 't': expect("true");  return Boolean.TRUE;
            case 'f': expect("false"); return Boolean.FALSE;
            case 'n': expect("null");  return null;
            default:  return parseNumber();
        }
    }

    private void expect(String literal) {
        if (!src.startsWith(literal, pos)) {
            throw error("expected '" + literal + "'");
        }
        pos += literal.length();
    }

    private Map<String, Object> parseObject() {
        Map<String, Object> map = new LinkedHashMap<String, Object>();
        pos++; // {
        skipWs();
        if (pos < src.length() && src.charAt(pos) == '}') {
            pos++;
            return map;
        }
        while (true) {
            skipWs();
            if (pos >= src.length() || src.charAt(pos) != '"') {
                throw error("expected object key");
            }
            String key = parseString();
            skipWs();
            if (pos >= src.length() || src.charAt(pos) != ':') {
                throw error("expected ':'");
            }
            pos++;
            Object value = parseValue();
            map.put(key, value);
            skipWs();
            if (pos >= src.length()) {
                throw error("unterminated object");
            }
            char c = src.charAt(pos++);
            if (c == '}') {
                break;
            }
            if (c != ',') {
                throw error("expected ',' or '}'");
            }
        }
        return map;
    }

    private List<Object> parseArray() {
        List<Object> list = new ArrayList<Object>();
        pos++; // [
        skipWs();
        if (pos < src.length() && src.charAt(pos) == ']') {
            pos++;
            return list;
        }
        while (true) {
            Object value = parseValue();
            list.add(value);
            skipWs();
            if (pos >= src.length()) {
                throw error("unterminated array");
            }
            char c = src.charAt(pos++);
            if (c == ']') {
                break;
            }
            if (c != ',') {
                throw error("expected ',' or ']'");
            }
        }
        return list;
    }

    private String parseString() {
        if (pos >= src.length() || src.charAt(pos) != '"') {
            throw error("expected string");
        }
        pos++;
        StringBuilder sb = new StringBuilder();
        while (true) {
            if (pos >= src.length()) {
                throw error("unterminated string");
            }
            char c = src.charAt(pos++);
            if (c == '"') {
                break;
            }
            if (c != '\\') {
                sb.append(c);
                continue;
            }
            if (pos >= src.length()) {
                throw error("unterminated escape");
            }
            char esc = src.charAt(pos++);
            switch (esc) {
                case '"':  sb.append('"');  break;
                case '\\': sb.append('\\'); break;
                case '/':  sb.append('/');  break;
                case 'b':  sb.append('\b'); break;
                case 'f':  sb.append('\f'); break;
                case 'n':  sb.append('\n'); break;
                case 'r':  sb.append('\r'); break;
                case 't':  sb.append('\t'); break;
                case 'u':
                    if (pos + 4 > src.length()) {
                        throw error("bad unicode escape");
                    }
                    String hex = src.substring(pos, pos + 4);
                    pos += 4;
                    try {
                        sb.append((char) Integer.parseInt(hex, 16));
                    } catch (NumberFormatException ex) {
                        throw error("bad unicode escape \\u" + hex);
                    }
                    break;
                default:
                    throw error("bad escape \\" + esc);
            }
        }
        return sb.toString();
    }

    private Object parseNumber() {
        int start = pos;
        if (pos < src.length() && src.charAt(pos) == '-') {
            pos++;
        }
        while (pos < src.length()) {
            char c = src.charAt(pos);
            if ((c >= '0' && c <= '9') || c == '.' || c == 'e' || c == 'E' || c == '+' || c == '-') {
                pos++;
            } else {
                break;
            }
        }
        if (start == pos) {
            throw error("expected value");
        }
        String number = src.substring(start, pos);
        try {
            return Double.valueOf(number);
        } catch (NumberFormatException ex) {
            throw error("bad number '" + number + "'");
        }
    }
}

// -----------------------------------------------------------------------------
// IR model
// -----------------------------------------------------------------------------
class ParamInfo {
    String name = "";
    String type = "?";
}

class FieldInfo {
    String name = "";
    String type = "?";
    List<String> mods = new ArrayList<String>();
}

class MethodInfo {
    String name = "";
    String returnType = "void";
    List<ParamInfo> params = new ArrayList<ParamInfo>();
    List<String> mods = new ArrayList<String>();
    Map<String, String> varTypes = new LinkedHashMap<String, String>();
    List<Map<String, Object>> code = new ArrayList<Map<String, Object>>();
}

class ClassInfo {
    String name = "";
    String superName = "";
    List<String> mods = new ArrayList<String>();
    List<FieldInfo> fields = new ArrayList<FieldInfo>();
    List<MethodInfo> methods = new ArrayList<MethodInfo>();
}

class Model {

    final List<ClassInfo> classes = new ArrayList<ClassInfo>();
    final Map<String, ClassInfo> byName = new HashMap<String, ClassInfo>();

    static Model from(Object root) {
        Map<String, Object> rootMap = J.map(root);
        Model model = new Model();

        for (Object classObj : J.list(rootMap.get("classes"))) {
            Map<String, Object> cm = J.map(classObj);
            ClassInfo ci = new ClassInfo();
            ci.name = J.str(cm.get("name"));
            ci.superName = J.str(cm.get("super"));
            ci.mods = J.strings(cm.get("modifiers"));

            for (Object fieldObj : J.list(cm.get("fields"))) {
                Map<String, Object> fm = J.map(fieldObj);
                FieldInfo fi = new FieldInfo();
                fi.name = J.str(fm.get("name"));
                fi.type = J.str(fm.get("type"));
                fi.mods = J.strings(fm.get("modifiers"));
                ci.fields.add(fi);
            }

            for (Object methodObj : J.list(cm.get("methods"))) {
                Map<String, Object> mm = J.map(methodObj);
                MethodInfo mi = new MethodInfo();
                mi.name = J.str(mm.get("name"));
                mi.returnType = J.str(mm.get("returnType"));
                mi.mods = J.strings(mm.get("modifiers"));
                for (Object paramObj : J.list(mm.get("params"))) {
                    Map<String, Object> pm = J.map(paramObj);
                    ParamInfo pi = new ParamInfo();
                    pi.name = J.str(pm.get("name"));
                    pi.type = J.str(pm.get("type"));
                    mi.params.add(pi);
                }
                Map<String, Object> vars = J.map(mm.get("varTypes"));
                for (Map.Entry<String, Object> entry : vars.entrySet()) {
                    mi.varTypes.put(entry.getKey(), J.str(entry.getValue()));
                }
                for (Object codeObj : J.list(mm.get("code"))) {
                    mi.code.add(J.map(codeObj));
                }
                ci.methods.add(mi);
            }
            model.classes.add(ci);
        }

        for (ClassInfo ci : model.classes) {
            model.byName.put(ci.name, ci);
        }
        return model;
    }

    ClassInfo classOf(String name) {
        return byName.get(name);
    }

    FieldInfo findField(String className, String fieldName) {
        String current = className;
        Set<String> visited = new HashSet<String>();
        while (current != null && !current.isEmpty() && visited.add(current)) {
            ClassInfo ci = byName.get(current);
            if (ci == null) {
                return null;
            }
            for (FieldInfo fi : ci.fields) {
                if (fi.name.equals(fieldName)) {
                    return fi;
                }
            }
            current = ci.superName;
        }
        return null;
    }

    MethodInfo findMethod(String className, String methodName, int argCount) {
        String current = className;
        Set<String> visited = new HashSet<String>();
        while (current != null && !current.isEmpty() && visited.add(current)) {
            ClassInfo ci = byName.get(current);
            if (ci == null) {
                return null;
            }
            MethodInfo found = findIn(ci, methodName, argCount);
            if (found != null) {
                return found;
            }
            current = ci.superName;
        }
        return null;
    }

    MethodInfo findIn(ClassInfo ci, String methodName, int argCount) {
        for (MethodInfo mi : ci.methods) {
            if (mi.name.equals(methodName) && mi.params.size() == argCount) {
                return mi;
            }
        }
        return null;
    }
}

// -----------------------------------------------------------------------------
// Small helpers around the parsed JSON values
// -----------------------------------------------------------------------------
class J {

    @SuppressWarnings("unchecked")
    static Map<String, Object> map(Object o) {
        if (o instanceof Map) {
            return (Map<String, Object>) o;
        }
        return Collections.emptyMap();
    }

    @SuppressWarnings("unchecked")
    static List<Object> list(Object o) {
        if (o instanceof List) {
            return (List<Object>) o;
        }
        return Collections.emptyList();
    }

    static String str(Object o) {
        return o == null ? "" : String.valueOf(o);
    }

    static int integer(Object o) {
        if (o instanceof Number) {
            return ((Number) o).intValue();
        }
        if (o instanceof String) {
            try {
                return Integer.parseInt(((String) o).trim());
            } catch (NumberFormatException ex) {
                return 0;
            }
        }
        return 0;
    }

    static List<String> strings(Object o) {
        List<String> out = new ArrayList<String>();
        for (Object item : list(o)) {
            out.add(str(item));
        }
        return out;
    }
}

// -----------------------------------------------------------------------------
// JVM type helpers
// -----------------------------------------------------------------------------
class Types {

    static String base(String type) {
        String t = type == null ? "?" : type;
        while (t.endsWith("[]")) {
            t = t.substring(0, t.length() - 2);
        }
        return t;
    }

    static int dims(String type) {
        int d = 0;
        String t = type == null ? "" : type;
        while (t.endsWith("[]")) {
            t = t.substring(0, t.length() - 2);
            d++;
        }
        return d;
    }

    static boolean isPrimitiveBase(String b) {
        return b.equals("int") || b.equals("float") || b.equals("boolean")
                || b.equals("char") || b.equals("long") || b.equals("double")
                || b.equals("void") || b.equals("null");
    }

    static boolean isRef(String type) {
        if (type == null || type.isEmpty()) {
            return false;
        }
        return dims(type) > 0 || !isPrimitiveBase(base(type));
    }

    static boolean isFloat(String type) {
        return base(type).equals("float") || base(type).equals("double");
    }

    static String primDesc(String b) {
        if (b.equals("int"))     return "I";
        if (b.equals("float"))   return "F";
        if (b.equals("boolean")) return "Z";
        if (b.equals("char"))    return "C";
        if (b.equals("long"))    return "J";
        if (b.equals("double"))  return "D";
        if (b.equals("void"))    return "V";
        return "V";
    }

    static String desc(String type) {
        String t = type == null ? "?" : type;
        int d = dims(t);
        String b = base(t);
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < d; i++) {
            sb.append('[');
        }
        if (b.equals("String")) {
            sb.append("Ljava/lang/String;");
        } else if (b.equals("null")) {
            sb.append("Ljava/lang/Object;");
        } else if (isPrimitiveBase(b)) {
            sb.append(primDesc(b));
        } else {
            sb.append('L').append(b).append(';');
        }
        return sb.toString();
    }

    static String internalName(String type) {
        String b = base(type);
        if (b.equals("String")) {
            return "java/lang/String";
        }
        return b;
    }

    static String elementType(String arrayType) {
        if (arrayType != null && arrayType.endsWith("[]")) {
            return arrayType.substring(0, arrayType.length() - 2);
        }
        return "?";
    }

    static int loadOp(String type) {
        if (isRef(type)) return Opcodes.ALOAD;
        String b = base(type);
        if (b.equals("float")) return Opcodes.FLOAD;
        if (b.equals("long")) return Opcodes.LLOAD;
        if (b.equals("double")) return Opcodes.DLOAD;
        return Opcodes.ILOAD;
    }

    static int storeOp(String type) {
        if (isRef(type)) return Opcodes.ASTORE;
        String b = base(type);
        if (b.equals("float")) return Opcodes.FSTORE;
        if (b.equals("long")) return Opcodes.LSTORE;
        if (b.equals("double")) return Opcodes.DSTORE;
        return Opcodes.ISTORE;
    }

    static int returnOp(String type) {
        if (isRef(type)) return Opcodes.ARETURN;
        String b = base(type);
        if (b.equals("void")) return Opcodes.RETURN;
        if (b.equals("float")) return Opcodes.FRETURN;
        if (b.equals("long")) return Opcodes.LRETURN;
        if (b.equals("double")) return Opcodes.DRETURN;
        return Opcodes.IRETURN;
    }

    static int size(String type) {
        if (isRef(type)) return 1;
        String b = base(type);
        if (b.equals("long") || b.equals("double")) return 2;
        return 1;
    }

    static int arrayLoadOp(String element) {
        if (isRef(element)) return Opcodes.AALOAD;
        String base = base(element);
        if (base.equals("float"))   return Opcodes.FALOAD;
        if (base.equals("boolean")) return Opcodes.BALOAD;
        if (base.equals("char"))    return Opcodes.CALOAD;
        return Opcodes.IALOAD;
    }

    static int arrayStoreOp(String element) {
        if (isRef(element)) return Opcodes.AASTORE;
        String base = base(element);
        if (base.equals("float"))   return Opcodes.FASTORE;
        if (base.equals("boolean")) return Opcodes.BASTORE;
        if (base.equals("char"))    return Opcodes.CASTORE;
        return Opcodes.IASTORE;
    }

    static int newArrayType(String element) {
        String base = base(element);
        if (base.equals("float"))   return Opcodes.T_FLOAT;
        if (base.equals("boolean")) return Opcodes.T_BOOLEAN;
        if (base.equals("char"))    return Opcodes.T_CHAR;
        if (base.equals("long"))    return Opcodes.T_LONG;
        if (base.equals("double"))  return Opcodes.T_DOUBLE;
        return Opcodes.T_INT;
    }
}

// -----------------------------------------------------------------------------
// IR -> JVM emitter
// -----------------------------------------------------------------------------
class Emitter implements Opcodes {

    final ClassInfo ci;
    final Model model;

    ClassWriter cw;
    MethodVisitor mv;
    String curReturn = "void";
    boolean curStatic = false;
    int nextSlot = 0;

    final Map<String, LocalVar> locals = new LinkedHashMap<String, LocalVar>();
    final Map<String, Label> labels = new HashMap<String, Label>();
    final List<String> pendingParams = new ArrayList<String>();
    final Deque<PendingNew> pendingNew = new ArrayDeque<PendingNew>();

    static class LocalVar {
        final int slot;
        final String type;

        LocalVar(int slot, String type) {
            this.slot = slot;
            this.type = type;
        }
    }

    static class PendingNew {
        final String temp;
        final String className;

        PendingNew(String temp, String className) {
            this.temp = temp;
            this.className = className;
        }
    }

    static class SafeClassWriter extends ClassWriter {
        SafeClassWriter(int flags) {
            super(flags);
        }

        @Override
        protected String getCommonSuperClass(String type1, String type2) {
            if (type1.equals(type2)) {
                return type1;
            }
            return "java/lang/Object";
        }
    }

    Emitter(ClassInfo ci, Model model) {
        this.ci = ci;
        this.model = model;
    }

    // -------------------------------------------------------------------------
    // Class generation
    // -------------------------------------------------------------------------
    byte[] build() {
        cw = new SafeClassWriter(ClassWriter.COMPUTE_FRAMES | ClassWriter.COMPUTE_MAXS);

        int access = ACC_PUBLIC | ACC_SUPER;
        if (has(ci.mods, "abstract")) access |= ACC_ABSTRACT;
        if (has(ci.mods, "final"))    access |= ACC_FINAL;

        String superName = ci.superName.isEmpty() ? "java/lang/Object" : ci.superName;
        cw.visit(V1_8, access, ci.name, null, superName, null);

        for (FieldInfo field : ci.fields) {
            int fieldAccess = memberAccess(field.mods, true);
            if (has(field.mods, "static"))    fieldAccess |= ACC_STATIC;
            if (has(field.mods, "final"))     fieldAccess |= ACC_FINAL;
            if (has(field.mods, "volatile"))  fieldAccess |= ACC_VOLATILE;
            if (has(field.mods, "transient")) fieldAccess |= ACC_TRANSIENT;
            cw.visitField(fieldAccess, field.name, Types.desc(field.type), null, null).visitEnd();
        }

        boolean hasConstructor = false;
        for (MethodInfo method : ci.methods) {
            if (method.name.equals("<init>")) {
                hasConstructor = true;
            }
            emitMethod(method);
        }
        if (!hasConstructor) {
            emitDefaultConstructor();
        }

        cw.visitEnd();
        return cw.toByteArray();
    }

    static boolean has(List<String> mods, String mod) {
        return mods != null && mods.contains(mod);
    }

    static int memberAccess(List<String> mods, boolean defaultPublic) {
        int access = 0;
        if (has(mods, "public")) {
            access |= ACC_PUBLIC;
        } else if (has(mods, "private")) {
            access |= ACC_PRIVATE;
        } else if (has(mods, "protected")) {
            access |= ACC_PROTECTED;
        } else if (defaultPublic) {
            access |= ACC_PUBLIC;
        }
        if (has(mods, "static"))       access |= ACC_STATIC;
        if (has(mods, "final"))        access |= ACC_FINAL;
        if (has(mods, "abstract"))     access |= ACC_ABSTRACT;
        if (has(mods, "synchronized")) access |= ACC_SYNCHRONIZED;
        if (has(mods, "native"))       access |= ACC_NATIVE;
        return access;
    }

    void emitDefaultConstructor() {
        MethodInfo ctor = new MethodInfo();
        ctor.name = "<init>";
        ctor.returnType = "void";
        ctor.mods.add("public");
        emitMethod(ctor);
    }

    String superInternal() {
        if (ci.superName == null || ci.superName.isEmpty()) {
            return "java/lang/Object";
        }
        ClassInfo sup = model.classOf(ci.superName);
        if (sup == null) {
            return "java/lang/Object";
        }
        MethodInfo noArg = model.findIn(sup, "<init>", 0);
        // The parser has no super(...) syntax, so only a no-arg super call is
        // representable.  Fall back to Object when no such constructor exists.
        return noArg != null ? sup.name : "java/lang/Object";
    }

    static String methodDescriptor(MethodInfo method) {
        StringBuilder sb = new StringBuilder("(");
        for (ParamInfo param : method.params) {
            sb.append(Types.desc(param.type));
        }
        sb.append(')').append(Types.desc(method.returnType));
        return sb.toString();
    }

    void emitMethod(MethodInfo method) {
        int access = memberAccess(method.mods, true);
        if (method.name.equals("<init>")) {
            access &= ~ACC_STATIC;
        }
        String descriptor = methodDescriptor(method);
        mv = cw.visitMethod(access, method.name, descriptor, null, null);

        boolean noCode = has(method.mods, "abstract") || has(method.mods, "native");
        if (noCode) {
            mv.visitEnd();
            return;
        }

        curReturn = method.returnType;
        curStatic = has(method.mods, "static");
        locals.clear();
        labels.clear();
        pendingParams.clear();
        pendingNew.clear();
        nextSlot = curStatic ? 0 : 1;

        // Parameters first, then every variable/temporary recorded by the IR.
        for (ParamInfo param : method.params) {
            locals.put(param.name, alloc(param.type));
        }
        for (Map.Entry<String, String> entry : method.varTypes.entrySet()) {
            if (!locals.containsKey(entry.getKey())) {
                String t = entry.getValue();
                if (t == null || t.isEmpty() || t.equals("?")) {
                    t = "int";
                }
                locals.put(entry.getKey(), alloc(t));
            }
        }

        mv.visitCode();

        if (method.name.equals("<init>")) {
            mv.visitVarInsn(ALOAD, 0);
            mv.visitMethodInsn(INVOKESPECIAL, superInternal(), "<init>", "()V", false);
        }

        for (Map<String, Object> ins : method.code) {
            emitInstr(ins);
        }

        // Guarantee a terminal instruction.  ASM discards unreachable code.
        if (curReturn.equals("void") || method.name.equals("<init>")) {
            mv.visitInsn(RETURN);
        } else {
            emitDefaultValue(curReturn);
            mv.visitInsn(Types.returnOp(curReturn));
        }

        mv.visitMaxs(0, 0);
        mv.visitEnd();
    }

    LocalVar alloc(String type) {
        LocalVar local = new LocalVar(nextSlot, type);
        nextSlot += Types.size(type);
        return local;
    }

    void loadLocal(LocalVar local) {
        mv.visitVarInsn(Types.loadOp(local.type), local.slot);
    }

    void storeLocal(LocalVar local) {
        mv.visitVarInsn(Types.storeOp(local.type), local.slot);
    }

    // -------------------------------------------------------------------------
    // Instruction dispatch
    // -------------------------------------------------------------------------
    void emitInstr(Map<String, Object> ins) {
        String op = J.str(ins.get("op"));
        String result = J.str(ins.get("result"));
        String arg1 = J.str(ins.get("arg1"));
        String arg2 = J.str(ins.get("arg2"));
        String resultType = J.str(ins.get("resultType"));
        String arg1Type = J.str(ins.get("arg1Type"));
        String arg2Type = J.str(ins.get("arg2Type"));

        if (op.equals("LABEL")) {
            mv.visitLabel(label(result));
            return;
        }
        if (op.equals("GOTO")) {
            mv.visitJumpInsn(GOTO, label(result));
            return;
        }
        if (op.equals("IF_TRUE") || op.equals("IF_FALSE")) {
            pushValue(arg1, arg1Type);
            mv.visitJumpInsn(op.equals("IF_TRUE") ? IFNE : IFEQ, label(result));
            return;
        }
        if (op.equals("NOP")) {
            return;
        }
        if (op.equals("ASSIGN") || op.equals("COPY")) {
            String targetType = typeOfTarget(result, resultType);
            pushValue(arg1, targetType);
            storeName(result, targetType);
            return;
        }
        if (op.equals("PARAM")) {
            pendingParams.add(arg1);
            return;
        }
        if (op.equals("CALL")) {
            emitCall(result, resultType, arg1, arg1Type, J.integer(ins.get("arg2")));
            return;
        }
        if (op.equals("NEW_OBJ")) {
            pendingNew.push(new PendingNew(result, arg1));
            return;
        }
        if (op.equals("NEW_ARRAY")) {
            pushValue(arg2, "int");
            if (Types.dims(arg1) == 0 && Types.isPrimitiveBase(Types.base(arg1))) {
                mv.visitIntInsn(NEWARRAY, Types.newArrayType(arg1));
            } else {
                mv.visitTypeInsn(ANEWARRAY, Types.internalName(arg1));
            }
            storeName(result, resultType);
            return;
        }
        if (op.equals("ARR_LOAD")) {
            String arrayType = !arg1Type.isEmpty() ? arg1Type : typeOfValue(arg1);
            String element = Types.elementType(arrayType);
            pushValue(arg1, arrayType);
            pushValue(arg2, "int");
            mv.visitInsn(Types.arrayLoadOp(element));
            storeName(result, resultType);
            return;
        }
        if (op.equals("ARR_STORE")) {
            String arrayType = !arg1Type.isEmpty() ? arg1Type : typeOfValue(arg1);
            String element = Types.elementType(arrayType);
            pushValue(arg1, arrayType);
            pushValue(arg2, "int");
            pushValue(result, element);
            mv.visitInsn(Types.arrayStoreOp(element));
            return;
        }
        if (op.equals("GET_FIELD")) {
            emitGetField(result, resultType, arg1, arg1Type, arg2);
            return;
        }
        if (op.equals("PUT_FIELD")) {
            emitPutField(result, resultType, arg1, arg1Type, arg2, arg2Type);
            return;
        }
        if (op.equals("PRINT") || op.equals("PRINTLN")) {
            emitPrint(op.equals("PRINTLN"), arg1, arg1Type);
            return;
        }
        if (op.equals("RETURN")) {
            pushValue(arg1, curReturn);
            mv.visitInsn(Types.returnOp(curReturn));
            return;
        }
        if (op.equals("RETURN_VOID")) {
            mv.visitInsn(RETURN);
            return;
        }
        if (op.equals("CAST_INT") || op.equals("CAST_FLOAT")) {
            String from = !arg1Type.isEmpty() ? arg1Type : typeOfValue(arg1);
            String to = resultType.isEmpty() ? "int" : resultType;
            pushValue(arg1, from);
            emitConvert(from, to);
            storeName(result, to);
            return;
        }
        if (op.equals("NEG") || op.equals("NOT")) {
            String t = !arg1Type.isEmpty() ? arg1Type : typeOfValue(arg1);
            pushValue(arg1, t);
            if (op.equals("NEG")) {
                mv.visitInsn(Types.isFloat(t) ? FNEG : INEG);
            } else {
                mv.visitInsn(ICONST_1);
                mv.visitInsn(IXOR);
            }
            storeName(result, resultType.isEmpty() ? t : resultType);
            return;
        }
        if (op.equals("CONCAT")) {
            mv.visitTypeInsn(NEW, "java/lang/StringBuilder");
            mv.visitInsn(DUP);
            mv.visitMethodInsn(INVOKESPECIAL, "java/lang/StringBuilder", "<init>", "()V", false);
            String t1 = !arg1Type.isEmpty() ? arg1Type : typeOfValue(arg1);
            String t2 = !arg2Type.isEmpty() ? arg2Type : typeOfValue(arg2);
            pushValue(arg1, t1);
            appendToStringBuilder(t1);
            pushValue(arg2, t2);
            appendToStringBuilder(t2);
            mv.visitMethodInsn(INVOKEVIRTUAL, "java/lang/StringBuilder", "toString",
                    "()Ljava/lang/String;", false);
            storeName(result, "String");
            return;
        }
        if (op.equals("ADD") || op.equals("SUB") || op.equals("MUL")
                || op.equals("DIV") || op.equals("MOD")) {
            boolean useFloat = Types.isFloat(resultType)
                    || Types.isFloat(arg1Type) || Types.isFloat(arg2Type);
            String operand = useFloat ? "float" : "int";
            pushValue(arg1, operand);
            pushValue(arg2, operand);
            int jvmOp;
            if (op.equals("ADD"))      jvmOp = useFloat ? FADD : IADD;
            else if (op.equals("SUB")) jvmOp = useFloat ? FSUB : ISUB;
            else if (op.equals("MUL")) jvmOp = useFloat ? FMUL : IMUL;
            else if (op.equals("DIV")) jvmOp = useFloat ? FDIV : IDIV;
            else                       jvmOp = useFloat ? FREM : IREM;
            mv.visitInsn(jvmOp);
            storeName(result, useFloat ? "float" : "int");
            return;
        }
        if (op.equals("AND") || op.equals("OR")) {
            pushValue(arg1, "boolean");
            pushValue(arg2, "boolean");
            mv.visitInsn(op.equals("AND") ? IAND : IOR);
            storeName(result, "boolean");
            return;
        }
        if (op.equals("LT") || op.equals("LE") || op.equals("GT")
                || op.equals("GE") || op.equals("EQ") || op.equals("NE")) {
            emitComparison(op, result, arg1, arg1Type, arg2, arg2Type);
            return;
        }

        throw new RuntimeException("Unsupported IR opcode '" + op + "' in "
                + ci.name + "." + currentMethodName());
    }

    String currentMethodName() {
        return "";
    }

    // -------------------------------------------------------------------------
    // Values, locals and fields
    // -------------------------------------------------------------------------
    boolean isLiteral(String v) {
        if (v == null || v.isEmpty()) return false;
        if (v.equals("true") || v.equals("false") || v.equals("null")) return true;
        if (v.startsWith("\"") && v.endsWith("\"")) return true;
        if (v.startsWith("'") && v.endsWith("'")) return true;
        char c = v.charAt(0);
        return (c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.';
    }

    String literalType(String value) {
        if (value == null || value.isEmpty()) return "?";
        if (value.equals("true") || value.equals("false")) return "boolean";
        if (value.equals("null")) return "null";
        if (value.startsWith("\"")) return "String";
        if (value.startsWith("'")) return "char";
        if (value.indexOf('.') >= 0 || value.endsWith("f") || value.endsWith("F")
                || value.indexOf('e') >= 0 || value.indexOf('E') >= 0) {
            return "float";
        }
        return "int";
    }

    String typeOfValue(String name) {
        if (name == null || name.isEmpty()) return "void";
        if (isLiteral(name)) {
            if (name.equals("true") || name.equals("false")) return "boolean";
            if (name.equals("null")) return "null";
            if (name.startsWith("\"")) return "String";
            if (name.startsWith("'")) return "char";
            if (name.indexOf('.') >= 0 || name.endsWith("f") || name.endsWith("F")) {
                return "float";
            }
            return "int";
        }
        LocalVar local = locals.get(name);
        if (local != null) {
            return local.type;
        }
        FieldInfo field = model.findField(ci.name, name);
        if (field != null) {
            return field.type;
        }
        if (name.equals("this")) return ci.name;
        return "int";
    }

    String typeOfTarget(String name, String annotated) {
        if (annotated != null && !annotated.isEmpty() && !annotated.equals("?")
                && !annotated.equals("void")) {
            return annotated;
        }
        return typeOfValue(name);
    }

    void pushValue(String value, String expectedType) {
        if (value == null || value.isEmpty()) {
            return;
        }
        if (isLiteral(value)) {
            pushLiteral(value, expectedType);
            // A textual literal may need widening/narrowing (e.g. "2" stored
            // into a float variable, or "3.14" cast to int), so convert from
            // the literal's natural type to the requested one.
            emitConvert(literalType(value), expectedType);
            return;
        }
        if (value.equals("this") || value.equals("super")) {
            mv.visitVarInsn(ALOAD, 0);
            return;
        }
        LocalVar local = locals.get(value);
        if (local != null) {
            loadLocal(local);
            emitConvert(local.type, expectedType);
            return;
        }
        FieldInfo field = model.findField(ci.name, value);
        if (field != null) {
            if (has(field.mods, "static")) {
                mv.visitFieldInsn(GETSTATIC, ci.name, field.name, Types.desc(field.type));
            } else {
                mv.visitVarInsn(ALOAD, 0);
                mv.visitFieldInsn(GETFIELD, ci.name, field.name, Types.desc(field.type));
            }
            emitConvert(field.type, expectedType);
            return;
        }
        throw new RuntimeException("Unknown value '" + value + "' in " + ci.name);
    }

    void pushLiteral(String value, String expectedType) {
        if (value.equals("true")) {
            mv.visitInsn(ICONST_1);
            return;
        }
        if (value.equals("false")) {
            mv.visitInsn(ICONST_0);
            return;
        }
        if (value.equals("null")) {
            mv.visitInsn(ACONST_NULL);
            return;
        }
        if (value.startsWith("\"") && value.endsWith("\"")) {
            mv.visitLdcInsn(unescape(value.substring(1, value.length() - 1)));
            return;
        }
        if (value.startsWith("'") && value.endsWith("'")) {
            String body = value.substring(1, value.length() - 1);
            char ch = unescape(body).isEmpty() ? '?' : unescape(body).charAt(0);
            pushInt(ch);
            return;
        }
        String clean = value;
        if (clean.endsWith("f") || clean.endsWith("F")) {
            clean = clean.substring(0, clean.length() - 1);
        }
        if (clean.indexOf('.') >= 0 || clean.indexOf('e') >= 0 || clean.indexOf('E') >= 0) {
            pushFloat(Double.parseDouble(clean));
        } else {
            pushInt(Long.parseLong(clean));
        }
    }

    String unescape(String s) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c != '\\' || i + 1 >= s.length()) {
                sb.append(c);
                continue;
            }
            char e = s.charAt(++i);
            switch (e) {
                case 'n': sb.append('\n'); break;
                case 't': sb.append('\t'); break;
                case 'r': sb.append('\r'); break;
                case 'b': sb.append('\b'); break;
                case 'f': sb.append('\f'); break;
                case '\\': sb.append('\\'); break;
                case '\'': sb.append('\''); break;
                case '"': sb.append('"'); break;
                default: sb.append(e); break;
            }
        }
        return sb.toString();
    }

    void storeName(String name, String type) {
        LocalVar local = locals.get(name);
        if (local != null) {
            emitConvert(type, local.type);
            storeLocal(local);
            return;
        }
        FieldInfo field = model.findField(ci.name, name);
        if (field == null) {
            throw new RuntimeException("Cannot store to unknown name '" + name
                    + "' in " + ci.name);
        }
        emitConvert(type, field.type);
        if (has(field.mods, "static")) {
            mv.visitFieldInsn(PUTSTATIC, ci.name, field.name, Types.desc(field.type));
        } else {
            LocalVar temp = alloc(field.type);
            storeLocal(temp);
            mv.visitVarInsn(ALOAD, 0);
            loadLocal(temp);
            mv.visitFieldInsn(PUTFIELD, ci.name, field.name, Types.desc(field.type));
        }
    }

    // -------------------------------------------------------------------------
    // Fields
    // -------------------------------------------------------------------------
    void emitGetField(String result, String resultType, String object,
                      String objectType, String fieldName) {
        String owner = (object == null || object.isEmpty() || object.equals("this"))
                ? ci.name : objectType;
        if (owner == null || owner.isEmpty() || owner.equals("?")) {
            owner = typeOfValue(object);
        }

        if (fieldName.equals("length") && Types.dims(owner) > 0) {
            pushValue(object, owner);
            mv.visitInsn(ARRAYLENGTH);
            storeName(result, "int");
            return;
        }

        FieldInfo field = model.findField(owner, fieldName);
        String ftype = field != null ? field.type : (resultType.isEmpty() ? "int" : resultType);

        if (field != null && has(field.mods, "static")) {
            mv.visitFieldInsn(GETSTATIC, Types.internalName(owner), fieldName,
                    Types.desc(ftype));
        } else {
            pushValue(object, owner);
            mv.visitFieldInsn(GETFIELD, Types.internalName(owner), fieldName,
                    Types.desc(ftype));
        }
        storeName(result, ftype);
    }

    void emitPutField(String value, String valueType, String object, String objectType,
                      String fieldName, String fieldType) {
        String owner = (object == null || object.isEmpty() || object.equals("this"))
                ? ci.name : objectType;
        if (owner == null || owner.isEmpty() || owner.equals("?")) {
            owner = typeOfValue(object);
        }
        FieldInfo field = model.findField(owner, fieldName);
        String ftype = field != null ? field.type
                : (fieldType == null || fieldType.isEmpty() ? "int" : fieldType);

        if (field != null && has(field.mods, "static")) {
            pushValue(value, ftype);
            mv.visitFieldInsn(PUTSTATIC, Types.internalName(owner), fieldName,
                    Types.desc(ftype));
        } else {
            pushValue(object, owner);
            pushValue(value, ftype);
            mv.visitFieldInsn(PUTFIELD, Types.internalName(owner), fieldName,
                    Types.desc(ftype));
        }
    }

    // -------------------------------------------------------------------------
    // Calls
    // -------------------------------------------------------------------------
    void emitCall(String result, String resultType, String target,
                  String receiverType, int argCount) {
        List<String> args = takeParams(argCount);

        if (target.endsWith(".<init>")) {
            emitConstructorCall(result, target.substring(0, target.length() - 7), args);
            return;
        }

        String receiver = "";
        String methodName = target;
        int dot = target.lastIndexOf('.');
        if (dot >= 0) {
            receiver = target.substring(0, dot);
            methodName = target.substring(dot + 1);
        }

        String owner = ci.name;
        boolean staticCall = false;

        if (!receiver.isEmpty()) {
            if (model.classOf(receiver) != null) {
                owner = receiver;
                staticCall = true;
            } else {
                owner = receiverType;
                if (owner == null || owner.isEmpty() || owner.equals("?")) {
                    owner = typeOfValue(receiver);
                }
            }
        }

        MethodInfo method = model.findMethod(owner, methodName, argCount);
        if (method == null && dot < 0) {
            method = model.findMethod(ci.name, methodName, argCount);
            owner = ci.name;
        }
        if (method == null) {
            throw new RuntimeException("Unknown method '" + methodName + "' with "
                    + argCount + " argument(s) in " + ci.name);
        }
        if (has(method.mods, "static")) {
            staticCall = true;
        }

        String descriptor = methodDescriptor(method);
        String internalOwner = Types.internalName(owner);

        if (staticCall) {
            pushArguments(args, method);
            mv.visitMethodInsn(INVOKESTATIC, internalOwner, methodName, descriptor, false);
        } else {
            if (receiver.isEmpty()) {
                mv.visitVarInsn(ALOAD, 0);
            } else {
                pushValue(receiver, owner);
            }
            pushArguments(args, method);
            mv.visitMethodInsn(INVOKEVIRTUAL, internalOwner, methodName, descriptor, false);
        }

        if (!result.isEmpty() && !method.returnType.equals("void")) {
            String rt = resultType.isEmpty() ? method.returnType : resultType;
            storeName(result, rt);
        }
    }

    void emitConstructorCall(String result, String className, List<String> args) {
        PendingNew pending = pendingNew.isEmpty() ? null : pendingNew.pop();
        String targetClass = (pending != null && !pending.className.isEmpty())
                ? pending.className : className;

        MethodInfo ctor = model.findMethod(targetClass, "<init>", args.size());
        String descriptor = ctor != null ? methodDescriptor(ctor)
                : "(" + repeatDesc("I", args.size()) + ")V";

        mv.visitTypeInsn(NEW, Types.internalName(targetClass));
        mv.visitInsn(DUP);
        if (ctor != null) {
            pushArguments(args, ctor);
        } else {
            for (String arg : args) {
                pushValue(arg, typeOfValue(arg));
            }
        }
        mv.visitMethodInsn(INVOKESPECIAL, Types.internalName(targetClass), "<init>",
                descriptor, false);

        String store = (pending != null && !pending.temp.isEmpty())
                ? pending.temp : result;
        if (!store.isEmpty()) {
            storeName(store, targetClass);
        }
    }

    String repeatDesc(String d, int n) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < n; i++) {
            sb.append(d);
        }
        return sb.toString();
    }

    List<String> takeParams(int count) {
        List<String> out = new ArrayList<String>();
        if (count <= 0) {
            return out;
        }
        int start = Math.max(0, pendingParams.size() - count);
        for (int i = start; i < pendingParams.size(); i++) {
            out.add(pendingParams.get(i));
        }
        while (pendingParams.size() > start) {
            pendingParams.remove(pendingParams.size() - 1);
        }
        return out;
    }

    void pushArguments(List<String> args, MethodInfo method) {
        for (int i = 0; i < args.size(); i++) {
            String expected = (method != null && i < method.params.size())
                    ? method.params.get(i).type : typeOfValue(args.get(i));
            pushValue(args.get(i), expected);
        }
    }

    // -------------------------------------------------------------------------
    // Comparisons and conversions
    // -------------------------------------------------------------------------
    void emitComparison(String op, String result, String a, String aType,
                        String b, String bType) {
        String ta = !aType.isEmpty() ? aType : typeOfValue(a);
        String tb = !bType.isEmpty() ? bType : typeOfValue(b);
        boolean reference = (op.equals("EQ") || op.equals("NE"))
                && (Types.isRef(ta) || Types.isRef(tb)
                    || ta.equals("null") || tb.equals("null"));
        boolean useFloat = !reference && (Types.isFloat(ta) || Types.isFloat(tb));

        pushValue(a, reference ? ta : (useFloat ? "float" : "int"));
        pushValue(b, reference ? tb : (useFloat ? "float" : "int"));

        Label trueLabel = new Label();
        Label endLabel = new Label();

        if (reference) {
            mv.visitJumpInsn(op.equals("EQ") ? IF_ACMPEQ : IF_ACMPNE, trueLabel);
        } else if (useFloat) {
            boolean useG = op.equals("LT") || op.equals("LE");
            mv.visitInsn(useG ? FCMPG : FCMPL);
            mv.visitJumpInsn(floatJump(op), trueLabel);
        } else {
            mv.visitJumpInsn(intJump(op), trueLabel);
        }

        mv.visitInsn(ICONST_0);
        mv.visitJumpInsn(GOTO, endLabel);
        mv.visitLabel(trueLabel);
        mv.visitInsn(ICONST_1);
        mv.visitLabel(endLabel);
        storeName(result, "boolean");
    }

    static int intJump(String op) {
        if (op.equals("LT")) return IF_ICMPLT;
        if (op.equals("LE")) return IF_ICMPLE;
        if (op.equals("GT")) return IF_ICMPGT;
        if (op.equals("GE")) return IF_ICMPGE;
        if (op.equals("EQ")) return IF_ICMPEQ;
        return IF_ICMPNE;
    }

    static int floatJump(String op) {
        if (op.equals("LT")) return IFLT;
        if (op.equals("LE")) return IFLE;
        if (op.equals("GT")) return IFGT;
        if (op.equals("GE")) return IFGE;
        if (op.equals("EQ")) return IFEQ;
        return IFNE;
    }

    void emitConvert(String from, String to) {
        if (from == null || to == null || from.isEmpty() || to.isEmpty()) {
            return;
        }
        if (from.equals(to) || from.equals("null") || to.equals("null")) {
            return;
        }
        if (Types.isRef(from) || Types.isRef(to)) {
            return;
        }
        String fb = Types.base(from);
        String tb = Types.base(to);
        if (tb.equals("float") && !fb.equals("float")) {
            mv.visitInsn(I2F);
        } else if (tb.equals("int") && fb.equals("float")) {
            mv.visitInsn(F2I);
        } else if (tb.equals("char") && !fb.equals("char")) {
            if (fb.equals("float")) {
                mv.visitInsn(F2I);
            }
            mv.visitInsn(I2C);
        }
    }

    void pushInt(long value) {
        if (value >= -1 && value <= 5) {
            mv.visitInsn((int) (ICONST_0 + value));
        } else if (value >= Byte.MIN_VALUE && value <= Byte.MAX_VALUE) {
            mv.visitIntInsn(BIPUSH, (int) value);
        } else if (value >= Short.MIN_VALUE && value <= Short.MAX_VALUE) {
            mv.visitIntInsn(SIPUSH, (int) value);
        } else {
            mv.visitLdcInsn(Integer.valueOf((int) value));
        }
    }

    void pushFloat(double value) {
        float f = (float) value;
        if (f == 0.0f) {
            mv.visitInsn(FCONST_0);
        } else if (f == 1.0f) {
            mv.visitInsn(FCONST_1);
        } else if (f == 2.0f) {
            mv.visitInsn(FCONST_2);
        } else {
            mv.visitLdcInsn(Float.valueOf(f));
        }
    }

    void emitDefaultValue(String type) {
        if (Types.isRef(type)) {
            mv.visitInsn(ACONST_NULL);
            return;
        }
        String base = Types.base(type);
        if (base.equals("float")) {
            mv.visitInsn(FCONST_0);
        } else if (base.equals("long")) {
            mv.visitInsn(LCONST_0);
        } else if (base.equals("double")) {
            mv.visitInsn(DCONST_0);
        } else {
            mv.visitInsn(ICONST_0);
        }
    }

    // -------------------------------------------------------------------------
    // Printing and string concatenation
    // -------------------------------------------------------------------------
    void emitPrint(boolean newline, String value, String valueType) {
        mv.visitFieldInsn(GETSTATIC, "java/lang/System", "out", "Ljava/io/PrintStream;");
        String type = !valueType.isEmpty() ? valueType : typeOfValue(value);
        pushValue(value, type);
        String desc = printDescriptor(type);
        mv.visitMethodInsn(INVOKEVIRTUAL, "java/io/PrintStream",
                newline ? "println" : "print", "(" + desc + ")V", false);
    }

    static String printDescriptor(String type) {
        String base = Types.base(type);
        if (base.equals("String"))  return "Ljava/lang/String;";
        if (Types.isRef(type))      return "Ljava/lang/Object;";
        if (base.equals("int"))     return "I";
        if (base.equals("float"))   return "F";
        if (base.equals("boolean")) return "Z";
        if (base.equals("char"))    return "C";
        return "Ljava/lang/Object;";
    }

    void appendToStringBuilder(String type) {
        String descriptor;
        String base = Types.base(type);
        if (base.equals("String")) {
            descriptor = "Ljava/lang/String;";
        } else if (Types.isRef(type)) {
            descriptor = "Ljava/lang/Object;";
        } else if (base.equals("int")) {
            descriptor = "I";
        } else if (base.equals("float")) {
            descriptor = "F";
        } else if (base.equals("boolean")) {
            descriptor = "Z";
        } else if (base.equals("char")) {
            descriptor = "C";
        } else {
            descriptor = "Ljava/lang/Object;";
        }
        mv.visitMethodInsn(INVOKEVIRTUAL, "java/lang/StringBuilder", "append",
                "(" + descriptor + ")Ljava/lang/StringBuilder;", false);
    }

    // -------------------------------------------------------------------------
    // Labels
    // -------------------------------------------------------------------------
    Label label(String name) {
        Label l = labels.get(name);
        if (l == null) {
            l = new Label();
            labels.put(name, l);
        }
        return l;
    }
}
