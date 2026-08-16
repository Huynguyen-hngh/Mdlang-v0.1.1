#pragma once
#include <string>
#include <vector>
#include <memory>
#include <cstdint>

enum class ExprKind : uint8_t { NUMBER, FLOAT, STRING, VAR, BINARY };
enum class StmtKind : uint8_t { DECLARE, ASSIGN, PRINT, IF, WHILE, INPUT };

struct Expr {
    ExprKind kind;
    explicit Expr(ExprKind k) : kind(k) {}
    virtual ~Expr() = default;
};

struct NumberExpr : Expr {
    int value;
    explicit NumberExpr(int v) : Expr(ExprKind::NUMBER), value(v) {}
};

struct FloatExpr : Expr {
    double value;
    explicit FloatExpr(double v) : Expr(ExprKind::FLOAT), value(v) {}
};

struct StringExpr : Expr {
    std::string value;
    explicit StringExpr(const std::string& v) : Expr(ExprKind::STRING), value(v) {}
};

struct VarExpr : Expr {
    std::string name;
    explicit VarExpr(const std::string& n) : Expr(ExprKind::VAR), name(n) {}
};

struct BinaryExpr : Expr {
    std::string op;
    std::unique_ptr<Expr> left, right;
    BinaryExpr(std::string o, std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
        : Expr(ExprKind::BINARY), op(std::move(o)), left(std::move(l)), right(std::move(r)) {}
};

struct Stmt {
    StmtKind kind;
    explicit Stmt(StmtKind k) : kind(k) {}
    virtual ~Stmt() = default;
};

struct DeclareStmt : Stmt {
    std::string type, name;
    std::unique_ptr<Expr> value;
    DeclareStmt(std::string t, std::string n, std::unique_ptr<Expr> v)
        : Stmt(StmtKind::DECLARE), type(std::move(t)), name(std::move(n)), value(std::move(v)) {}
};

struct AssignStmt : Stmt {
    std::string name;
    std::unique_ptr<Expr> value;
    AssignStmt(std::string n, std::unique_ptr<Expr> v)
        : Stmt(StmtKind::ASSIGN), name(std::move(n)), value(std::move(v)) {}
};

struct PrintStmt : Stmt {
    std::vector<std::unique_ptr<Expr>> expressions;
    explicit PrintStmt(std::vector<std::unique_ptr<Expr>> exprs) 
        : Stmt(StmtKind::PRINT), expressions(std::move(exprs)) {}
};

struct IfStmt : Stmt {
    std::unique_ptr<Expr> condition;
    std::vector<std::unique_ptr<Stmt>> ifBlock;
    std::vector<std::unique_ptr<Expr>> elifConditions;
    std::vector<std::vector<std::unique_ptr<Stmt>>> elifBlocks;
    std::vector<std::unique_ptr<Stmt>> elseBlock;
    IfStmt() : Stmt(StmtKind::IF) {}
};

struct WhileStmt : Stmt {
    std::unique_ptr<Expr> condition;
    std::vector<std::unique_ptr<Stmt>> body;
    WhileStmt(std::unique_ptr<Expr> cond, std::vector<std::unique_ptr<Stmt>> b)
        : Stmt(StmtKind::WHILE), condition(std::move(cond)), body(std::move(b)) {}
};

struct InputStmt : Stmt {
    std::vector<std::string> names;
    std::unique_ptr<Expr> prompt;
    InputStmt(std::vector<std::string> n, std::unique_ptr<Expr> p = nullptr)
        : Stmt(StmtKind::INPUT), names(std::move(n)), prompt(std::move(p)) {}
};