#include "ast_viz.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <vector>

namespace {

// -----------------------------------------------------------------------------
// Intermediate visual node
// -----------------------------------------------------------------------------
struct VizNode {
    std::string title;
    std::string detail;
    std::string kind;   // decl / stmt / expr / lit / root
    std::vector<std::pair<std::string, std::unique_ptr<VizNode>>> children;

    VizNode(std::string t, std::string d = "", std::string k = "expr")
        : title(std::move(t)), detail(std::move(d)), kind(std::move(k)) {}

    VizNode* add(const std::string& edge, std::unique_ptr<VizNode> child) {
        children.push_back({edge, std::move(child)});
        return children.back().second.get();
    }
};

std::string joinMods(const std::vector<std::string>& mods) {
    std::string out;
    for (const auto& m : mods) {
        if (!out.empty()) out += " ";
        out += m;
    }
    return out;
}

std::string withMods(const std::vector<std::string>& mods, const std::string& text) {
    std::string m = joinMods(mods);
    return m.empty() ? text : m + " " + text;
}

std::string paramsText(const std::vector<ParamNode>& params) {
    std::string out = "(";
    for (size_t i = 0; i < params.size(); ++i) {
        if (i) out += ", ";
        out += params[i].type.str() + " " + params[i].name;
    }
    out += ")";
    return out;
}

// -----------------------------------------------------------------------------
// AST -> VizNode
// -----------------------------------------------------------------------------
std::unique_ptr<VizNode> buildExpr(ExprNode* expr);

std::unique_ptr<VizNode> buildStmt(StmtNode* stmt);

std::unique_ptr<VizNode> buildParam(const ParamNode& p) {
    return std::make_unique<VizNode>("Param", p.type.str() + " " + p.name, "decl");
}

std::unique_ptr<VizNode> buildExpr(ExprNode* expr) {
    if (!expr) return nullptr;

    if (auto* e = dynamic_cast<IntLiteral*>(expr)) {
        return std::make_unique<VizNode>("IntLiteral", std::to_string(e->value), "lit");
    }
    if (auto* e = dynamic_cast<FloatLiteral*>(expr)) {
        std::ostringstream ss;
        ss << e->value;
        return std::make_unique<VizNode>("FloatLiteral", ss.str(), "lit");
    }
    if (auto* e = dynamic_cast<BoolLiteral*>(expr)) {
        return std::make_unique<VizNode>("BoolLiteral", e->value ? "true" : "false", "lit");
    }
    if (auto* e = dynamic_cast<CharLiteral*>(expr)) {
        return std::make_unique<VizNode>("CharLiteral", std::string("'") + e->value + "'", "lit");
    }
    if (auto* e = dynamic_cast<StringLiteral*>(expr)) {
        return std::make_unique<VizNode>("StringLiteral", "\"" + e->value + "\"", "lit");
    }
    if (dynamic_cast<NullLiteral*>(expr)) {
        return std::make_unique<VizNode>("NullLiteral", "null", "lit");
    }
    if (auto* e = dynamic_cast<IdentExpr*>(expr)) {
        return std::make_unique<VizNode>("Identifier", e->name, "lit");
    }

    if (auto* e = dynamic_cast<BinaryExpr*>(expr)) {
        auto node = std::make_unique<VizNode>("BinaryExpr", e->op);
        node->add("left",  buildExpr(e->left));
        node->add("right", buildExpr(e->right));
        return node;
    }
    if (auto* e = dynamic_cast<UnaryExpr*>(expr)) {
        auto node = std::make_unique<VizNode>(
            "UnaryExpr", (e->postfix ? "post-" : "pre-") + e->op);
        node->add("operand", buildExpr(e->operand));
        return node;
    }
    if (auto* e = dynamic_cast<AssignExpr*>(expr)) {
        auto node = std::make_unique<VizNode>("AssignExpr", e->op);
        node->add("target", buildExpr(e->target));
        node->add("value",  buildExpr(e->value));
        return node;
    }
    if (auto* e = dynamic_cast<CastExpr*>(expr)) {
        auto node = std::make_unique<VizNode>("CastExpr", "(" + e->castTo.str() + ")");
        node->add("expr", buildExpr(e->expr));
        return node;
    }
    if (auto* e = dynamic_cast<MethodCallExpr*>(expr)) {
        auto node = std::make_unique<VizNode>("MethodCall", e->methodName);
        if (e->object) node->add("object", buildExpr(e->object));
        for (auto* a : e->args) node->add("arg", buildExpr(a));
        return node;
    }
    if (auto* e = dynamic_cast<ArrayAccessExpr*>(expr)) {
        auto node = std::make_unique<VizNode>("ArrayAccess");
        node->add("array", buildExpr(e->array));
        node->add("index", buildExpr(e->index));
        return node;
    }
    if (auto* e = dynamic_cast<NewObjectExpr*>(expr)) {
        auto node = std::make_unique<VizNode>("NewObject", e->className);
        for (auto* a : e->args) node->add("arg", buildExpr(a));
        return node;
    }
    if (auto* e = dynamic_cast<NewArrayExpr*>(expr)) {
        auto node = std::make_unique<VizNode>("NewArray", e->elemType.str() + "[]");
        node->add("size", buildExpr(e->size));
        return node;
    }
    if (auto* e = dynamic_cast<FieldAccessExpr*>(expr)) {
        auto node = std::make_unique<VizNode>("FieldAccess", "." + e->field);
        node->add("object", buildExpr(e->object));
        return node;
    }
    if (auto* e = dynamic_cast<TernaryExpr*>(expr)) {
        auto node = std::make_unique<VizNode>("TernaryExpr");
        node->add("cond",  buildExpr(e->cond));
        node->add("then",  buildExpr(e->thenExpr));
        node->add("else",  buildExpr(e->elseExpr));
        return node;
    }

    return std::make_unique<VizNode>("ExprNode", expr->nodeType(), "expr");
}

std::unique_ptr<VizNode> buildStmt(StmtNode* stmt) {
    if (!stmt) return nullptr;

    if (auto* s = dynamic_cast<Block*>(stmt)) {
        auto node = std::make_unique<VizNode>("Block", "", "stmt");
        for (auto* child : s->stmts) node->add("", buildStmt(child));
        return node;
    }
    if (auto* s = dynamic_cast<VarDeclStmt*>(stmt)) {
        auto node = std::make_unique<VizNode>("VarDecl", s->type.str() + " " + s->name, "stmt");
        if (s->init) node->add("init", buildExpr(s->init));
        return node;
    }
    if (auto* s = dynamic_cast<ExprStmt*>(stmt)) {
        auto node = std::make_unique<VizNode>("ExprStmt", "", "stmt");
        node->add("", buildExpr(s->expr));
        return node;
    }
    if (auto* s = dynamic_cast<IfStmt*>(stmt)) {
        auto node = std::make_unique<VizNode>("IfStmt", "", "stmt");
        node->add("cond", buildExpr(s->cond));
        node->add("then", buildStmt(s->thenBranch));
        if (s->elseBranch) node->add("else", buildStmt(s->elseBranch));
        return node;
    }
    if (auto* s = dynamic_cast<WhileStmt*>(stmt)) {
        auto node = std::make_unique<VizNode>("WhileStmt", "", "stmt");
        node->add("cond", buildExpr(s->cond));
        node->add("body", buildStmt(s->body));
        return node;
    }
    if (auto* s = dynamic_cast<ForStmt*>(stmt)) {
        auto node = std::make_unique<VizNode>("ForStmt", "", "stmt");
        if (s->init)   node->add("init",   buildStmt(s->init));
        if (s->cond)   node->add("cond",   buildExpr(s->cond));
        if (s->update) node->add("update", buildExpr(s->update));
        node->add("body", buildStmt(s->body));
        return node;
    }
    if (auto* s = dynamic_cast<ReturnStmt*>(stmt)) {
        auto node = std::make_unique<VizNode>("ReturnStmt", "", "stmt");
        if (s->value) node->add("value", buildExpr(s->value));
        return node;
    }
    if (dynamic_cast<BreakStmt*>(stmt)) {
        return std::make_unique<VizNode>("BreakStmt", "", "stmt");
    }
    if (dynamic_cast<ContinueStmt*>(stmt)) {
        return std::make_unique<VizNode>("ContinueStmt", "", "stmt");
    }

    return std::make_unique<VizNode>("StmtNode", stmt->nodeType(), "stmt");
}

std::unique_ptr<VizNode> buildField(FieldDecl* field) {
    auto node = std::make_unique<VizNode>(
        "FieldDecl",
        withMods(field->modifiers, field->type.str() + " " + field->name),
        "decl");
    if (field->init) node->add("init", buildExpr(field->init));
    return node;
}

std::unique_ptr<VizNode> buildMethod(MethodDecl* method) {
    std::string title = (method->name == "<init>") ? "Constructor" : "MethodDecl";
    std::string detail;
    if (method->name == "<init>") {
        std::string clsName;
        // The constructor name is "<init>"; the class name is shown by the
        // enclosing ClassDecl, so just show the parameter list.
        detail = withMods(method->modifiers, paramsText(method->params));
    } else {
        detail = withMods(method->modifiers,
                          method->returnType.str() + " " + method->name +
                          paramsText(method->params));
    }

    auto node = std::make_unique<VizNode>(title, detail, "decl");
    for (const auto& p : method->params) node->add("param", buildParam(p));
    if (method->body) node->add("body", buildStmt(method->body));
    return node;
}

std::unique_ptr<VizNode> buildClass(ClassDecl* cls) {
    std::string detail = withMods(cls->modifiers, cls->name);
    if (!cls->superClass.empty()) detail += " extends " + cls->superClass;

    auto node = std::make_unique<VizNode>("ClassDecl", detail, "decl");
    for (auto* f : cls->fields)  node->add("field",  buildField(f));
    for (auto* m : cls->methods) node->add("method", buildMethod(m));
    return node;
}

std::unique_ptr<VizNode> buildProgram(const ProgramNode* program) {
    auto root = std::make_unique<VizNode>("Program",
        std::to_string(program->classes.size()) +
        (program->classes.size() == 1 ? " class" : " classes"), "root");
    for (auto* cls : program->classes) root->add("class", buildClass(cls));
    return root;
}

// -----------------------------------------------------------------------------
// ASCII tree
// -----------------------------------------------------------------------------
void renderNode(const VizNode& node, std::ostream& out,
                const std::string& prefix, bool isLast, bool isRoot,
                const std::string& edge) {
    std::string label = node.title;
    if (!node.detail.empty()) label += "  " + node.detail;
    if (!edge.empty()) label = edge + ": " + label;

    if (isRoot) {
        out << label << "\n";
    } else {
        out << prefix << (isLast ? "`-- " : "|-- ") << label << "\n";
    }

    std::string childPrefix = isRoot
        ? ""
        : prefix + (isLast ? "    " : "|   ");

    for (size_t i = 0; i < node.children.size(); ++i) {
        const auto& child = node.children[i];
        renderNode(*child.second, out, childPrefix,
                   i + 1 == node.children.size(), false, child.first);
    }
}

// -----------------------------------------------------------------------------
// SVG rendering
// -----------------------------------------------------------------------------
constexpr double PAD        = 40.0;
constexpr double HEADER_H   = 84.0;
constexpr double NODE_H     = 54.0;
constexpr double V_GAP      = 42.0;
constexpr double H_GAP      = 24.0;
constexpr double TITLE_FONT = 14.0;
constexpr double DETAIL_FONT = 12.0;
constexpr double CHAR_W     = 8.1;
constexpr double DETAIL_W   = 6.9;

std::string xmlEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 16);
    for (char c : s) {
        switch (c) {
            case '&':  out += "&amp;";  break;
            case '<':  out += "&lt;";   break;
            case '>':  out += "&gt;";   break;
            case '"':  out += "&quot;"; break;
            case '\'': out += "&apos;"; break;
            default:   out += c;        break;
        }
    }
    return out;
}

double nodeWidth(const VizNode& node) {
    double titleW  = (double)node.title.size() * CHAR_W;
    double detailW = (double)node.detail.size() * DETAIL_W;
    double w = std::max(titleW, detailW) + 28.0;
    return std::max(86.0, w);
}

double computeWidths(const VizNode& node,
                     std::map<const VizNode*, double>& nodeW,
                     std::map<const VizNode*, double>& subW) {
    nodeW[&node] = nodeWidth(node);
    double childrenW = 0.0;
    for (const auto& child : node.children) {
        childrenW += computeWidths(*child.second, nodeW, subW);
    }
    double w = node.children.empty()
        ? nodeW[&node] + H_GAP
        : std::max(nodeW[&node] + H_GAP, childrenW);
    subW[&node] = w;
    return w;
}

int computeDepth(const VizNode& node) {
    int depth = 0;
    for (const auto& child : node.children) {
        depth = std::max(depth, 1 + computeDepth(*child.second));
    }
    return depth;
}

void assignPositions(const VizNode& node, double left, int depth,
                     const std::map<const VizNode*, double>& subW,
                     std::map<const VizNode*, double>& x,
                     std::map<const VizNode*, double>& y) {
    x[&node] = left + subW.at(&node) / 2.0;
    y[&node] = HEADER_H + depth * (NODE_H + V_GAP);

    if (node.children.empty()) return;

    double childLeft = left;
    for (const auto& child : node.children) {
        assignPositions(*child.second, childLeft, depth + 1, subW, x, y);
        childLeft += subW.at(child.second.get());
    }

    double first = x.at(node.children.front().second.get());
    double last  = x.at(node.children.back().second.get());
    x[&node] = (first + last) / 2.0;
}

std::string kindClass(const std::string& kind) {
    if (kind == "root") return "root";
    if (kind == "decl") return "decl";
    if (kind == "stmt") return "stmt";
    if (kind == "lit")  return "lit";
    return "expr";
}

void renderSvgNode(const VizNode& node, std::ostream& out,
                   const std::map<const VizNode*, double>& nodeW,
                   const std::map<const VizNode*, double>& x,
                   const std::map<const VizNode*, double>& y,
                   const std::string& edge) {
    double cx = x.at(&node);
    double cy = y.at(&node);
    double w  = nodeW.at(&node);

    out << "  <rect class=\"node " << kindClass(node.kind) << "\" x=\""
        << (cx - w / 2.0) << "\" y=\"" << cy << "\" width=\"" << w
        << "\" height=\"" << NODE_H << "\" rx=\"9\"/>\n";

    if (node.detail.empty()) {
        out << "  <text class=\"title\" x=\"" << cx << "\" y=\""
            << (cy + NODE_H / 2.0 + 5.0) << "\">"
            << xmlEscape(node.title) << "</text>\n";
    } else {
        out << "  <text class=\"title\" x=\"" << cx << "\" y=\""
            << (cy + 22.0) << "\">" << xmlEscape(node.title) << "</text>\n";
        out << "  <text class=\"detail\" x=\"" << cx << "\" y=\""
            << (cy + 40.0) << "\">" << xmlEscape(node.detail) << "</text>\n";
    }

    if (!edge.empty()) {
        out << "  <text class=\"edge\" x=\"" << cx << "\" y=\""
            << (cy - 7.0) << "\">" << xmlEscape(edge) << "</text>\n";
    }

    for (const auto& child : node.children) {
        renderSvgNode(*child.second, out, nodeW, x, y, child.first);
    }
}

} // namespace

// -----------------------------------------------------------------------------
// Public API
// -----------------------------------------------------------------------------
void renderAstTree(const ProgramNode* program, std::ostream& out) {
    if (!program) {
        out << "(empty program)\n";
        return;
    }

    auto root = buildProgram(program);
    out << "=== Abstract Syntax Tree ===\n";
    renderNode(*root, out, "", true, true, "");
}

bool writeAstSvg(const ProgramNode* program,
                 const std::string& sourceName,
                 const std::string& path,
                 std::string& error) {
    if (!program) {
        error = "no program AST";
        return false;
    }

    auto root = buildProgram(program);

    std::map<const VizNode*, double> nodeW;
    std::map<const VizNode*, double> subW;
    std::map<const VizNode*, double> x;
    std::map<const VizNode*, double> y;

    computeWidths(*root, nodeW, subW);
    int maxDepth = computeDepth(*root);
    assignPositions(*root, 0.0, 0, subW, x, y);

    double treeWidth = subW.at(root.get());
    double svgWidth  = std::max(900.0, treeWidth + PAD * 2.0);
    double svgHeight = HEADER_H + (maxDepth + 1) * (NODE_H + V_GAP) + PAD;

    std::ostringstream out;
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 "
        << svgWidth << " " << svgHeight
        << "\" width=\"100%\" height=\"100%\" preserveAspectRatio=\"xMidYMin meet\">\n";
    out << "<defs>\n"
           "  <style><![CDATA[\n"
           "    text { font-family: Consolas, 'Courier New', monospace; }\n"
           "    .doc-title { font-size: 22px; font-weight: bold; fill: #0f172a; }\n"
           "    .doc-sub   { font-size: 13px; fill: #475569; }\n"
           "    .title     { font-size: 14px; font-weight: bold; fill: #0f172a; text-anchor: middle; }\n"
           "    .detail    { font-size: 12px; fill: #334155; text-anchor: middle; }\n"
           "    .edge      { font-size: 10px; fill: #64748b; text-anchor: middle; }\n"
           "    .node      { stroke-width: 1.5; }\n"
           "    .node.root { fill: #1e293b; stroke: #0f172a; }\n"
           "    .node.root + text.title, .node.root + text.title + text.detail { fill: #ffffff; }\n"
           "    .node.decl { fill: #e0f2fe; stroke: #0284c7; }\n"
           "    .node.stmt { fill: #fef3c7; stroke: #d97706; }\n"
           "    .node.expr { fill: #dcfce7; stroke: #16a34a; }\n"
           "    .node.lit  { fill: #f1f5f9; stroke: #64748b; }\n"
           "    .link      { stroke: #94a3b8; stroke-width: 1.6; fill: none; }\n"
           "    .legend    { font-size: 12px; fill: #334155; }\n"
           "  ]]></style>\n"
           "</defs>\n";
    out << "<rect x=\"0\" y=\"0\" width=\"" << svgWidth << "\" height=\""
        << svgHeight << "\" fill=\"#ffffff\"/>\n";

    out << "<text class=\"doc-title\" x=\"" << PAD << "\" y=\"34\">"
           "Abstract Syntax Tree</text>\n";
    out << "<text class=\"doc-sub\" x=\"" << PAD << "\" y=\"55\">source: "
        << xmlEscape(sourceName) << "</text>\n";

    // Legend (top-right).
    double lx = svgWidth - 500.0;
    if (lx < PAD + 320.0) lx = PAD + 320.0;
    const char* legend[] = {"Declaration", "Statement", "Expression", "Literal / Name"};
    const char* colors[] = {"#e0f2fe", "#fef3c7", "#dcfce7", "#f1f5f9"};
    for (int i = 0; i < 4; ++i) {
        double ix = lx + i * 120.0;
        out << "<rect x=\"" << ix << "\" y=\"24\" width=\"14\" height=\"14\" rx=\"3\" fill=\""
            << colors[i] << "\" stroke=\"#94a3b8\"/>\n";
        out << "<text class=\"legend\" x=\"" << (ix + 19) << "\" y=\"35\">"
            << legend[i] << "</text>\n";
    }

    // Connectors first so boxes draw on top.
    std::function<void(const VizNode&)> drawLinks = [&](const VizNode& n) {
        double px = x.at(&n);
        double py = y.at(&n) + NODE_H;
        double midY = py + V_GAP / 2.0;
        for (const auto& child : n.children) {
            double cx = x.at(child.second.get());
            double cy = y.at(child.second.get());
            out << "  <path class=\"link\" d=\"M " << px << " " << py
                << " V " << midY << " H " << cx << " V " << cy << "\"/>\n";
            drawLinks(*child.second);
        }
    };
    drawLinks(*root);

    renderSvgNode(*root, out, nodeW, x, y, "");
    out << "</svg>\n";

    std::ofstream f(path, std::ios::binary);
    if (!f) {
        error = "cannot open " + path;
        return false;
    }
    f << out.str();
    if (!f) {
        error = "write failed for " + path;
        return false;
    }
    return true;
}
