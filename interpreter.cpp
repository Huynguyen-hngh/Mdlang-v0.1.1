#include "interpreter.h"
#include <iostream>
#include <array>
#include <unordered_map>
#include <functional>
#include <cstdint>

Interpreter::Interpreter(const std::vector<std::unique_ptr<Stmt>>& program)
    : program(program) {
    environment = std::make_shared<Environment>();
}

// ==== OPTIMIZATION: Bảng Ánh Xạ Ép Kiểu Động Input ====
using TypeConverter = std::function<Value(const std::string&)>;
static const std::unordered_map<ValueType, TypeConverter> inputMap = {
    { ValueType::INTEGER, [](const std::string& in) { 
        try { return Value(std::stoi(in)); } catch (...) { return Value(0); } } },
    { ValueType::FLOAT, [](const std::string& in) { 
        try { return Value(std::stod(in)); } catch (...) { return Value(0.0); } } },
    { ValueType::STRING, [](const std::string& in) { return Value(in); } }
};

// ==== OPTIMIZATION: Statement Execution Dispatch Array O(1) ====
using StmtHandler = std::function<void(Interpreter*, const Stmt*)>;
static const std::array<StmtHandler, 6> stmtTable = {
    // 0: DECLARE
    [](Interpreter* interp, const Stmt* s) {
        auto d = static_cast<const DeclareStmt*>(s);
        interp->getEnv()->define(d->name, interp->eval(d->value.get()));
    },
    // 1: ASSIGN
    [](Interpreter* interp, const Stmt* s) {
        auto a = static_cast<const AssignStmt*>(s);
        interp->getEnv()->assign(a->name, interp->eval(a->value.get()));
    },
    // 2: PRINT
    [](Interpreter* interp, const Stmt* s) {
        auto p = static_cast<const PrintStmt*>(s);
        for (const auto& expr : p->expressions) {
            std::cout << interp->eval(expr.get()).toString();
        }
        std::cout << std::endl;
    },
    // 3: IF
    [](Interpreter* interp, const Stmt* s) {
        auto i = static_cast<const IfStmt*>(s);
        if (interp->eval(i->condition.get()).isTruthy()) {
            interp->executeBlock(i->ifBlock);
        } else {
            bool done = false;
            for (size_t k = 0; k < i->elifConditions.size(); ++k) {
                if (interp->eval(i->elifConditions[k].get()).isTruthy()) {
                    interp->executeBlock(i->elifBlocks[k]);
                    done = true; break;
                }
            }
            if (!done && !i->elseBlock.empty()) interp->executeBlock(i->elseBlock);
        }
    },
    // 4: WHILE
    [](Interpreter* interp, const Stmt* s) {
        auto w = static_cast<const WhileStmt*>(s);
        while (interp->eval(w->condition.get()).isTruthy()) {
            interp->executeBlock(w->body);
        }
    },
    // 5: INPUT
    [](Interpreter* interp, const Stmt* s) {
        auto in = static_cast<const InputStmt*>(s);
        if (in->prompt) std::cout << interp->eval(in->prompt.get()).toString();
        
        for (const auto& name : in->names) {
            std::string userInput;
            std::cin >> userInput;
            Value cur = interp->getEnv()->get(name);
            auto it = inputMap.find(cur.type);
            if (it != inputMap.end()) interp->getEnv()->assign(name, it->second(userInput));
            else interp->getEnv()->assign(name, Value(userInput));
        }
    }
};

void Interpreter::run() {
    for (const auto& stmt : program) execute(stmt.get());
}

void Interpreter::execute(const Stmt* stmt) {
    if (stmt) stmtTable[static_cast<size_t>(stmt->kind)](this, stmt);
}

void Interpreter::executeBlock(const std::vector<std::unique_ptr<Stmt>>& stmts) {
    auto previous = environment;
    environment = std::make_shared<Environment>(previous);
    try {
        for (const auto& s : stmts) execute(s.get());
    } catch (...) {
        environment = previous; throw;
    }
    environment = previous;
}

// ==== OPTIMIZATION: Binary Operator Matrix (32-bit Key) ====
constexpr uint32_t opKey(ValueType l, int op, ValueType r) {
    return (static_cast<uint32_t>(l) << 16) | (static_cast<uint32_t>(op) << 8) | static_cast<uint32_t>(r);
}
int getOpCode(const std::string& op) {
    if (op == "+") return 1; if (op == "-") return 2;
    if (op == "*") return 3; if (op == "/") return 4; return 5; // "=="
}

using BinHandler = std::function<Value(const Value&, const Value&)>;
static const std::unordered_map<uint32_t, BinHandler> binaryMatrix = {
    { opKey(ValueType::INTEGER, 1, ValueType::INTEGER), [](auto L, auto R){ return Value(L.i32 + R.i32); } },
    { opKey(ValueType::FLOAT, 1, ValueType::FLOAT), [](auto L, auto R){ return Value(L.f64 + R.f64); } },
    { opKey(ValueType::STRING, 1, ValueType::STRING), [](auto L, auto R){ return Value(L.s + R.s); } },
    { opKey(ValueType::INTEGER, 2, ValueType::INTEGER), [](auto L, auto R){ return Value(L.i32 - R.i32); } },
    { opKey(ValueType::INTEGER, 3, ValueType::INTEGER), [](auto L, auto R){ return Value(L.i32 * R.i32); } },
    { opKey(ValueType::INTEGER, 4, ValueType::INTEGER), [](auto L, auto R){ return Value(L.i32 / R.i32); } },
    { opKey(ValueType::INTEGER, 5, ValueType::INTEGER), [](auto L, auto R){ return Value(L.i32 == R.i32); } },
    { opKey(ValueType::STRING, 5, ValueType::STRING), [](auto L, auto R){ return Value(L.s == R.s); } }
};

// ==== Expr Evaluation ====
Value Interpreter::eval(const Expr* expr) {
    switch (expr->kind) {
        case ExprKind::NUMBER: return Value(static_cast<const NumberExpr*>(expr)->value);
        case ExprKind::FLOAT:  return Value(static_cast<const FloatExpr*>(expr)->value);
        case ExprKind::STRING: return Value(static_cast<const StringExpr*>(expr)->value);
        case ExprKind::VAR:    return environment->get(static_cast<const VarExpr*>(expr)->name);
        case ExprKind::BINARY: {
            auto b = static_cast<const BinaryExpr*>(expr);
            Value L = eval(b->left.get());
            Value R = eval(b->right.get());
            
            // Xử lý nới lỏng đặc biệt: Nếu nối chuỗi + Int/Float -> Tự chuyển thành String
            if (b->op == "+" && (L.type == ValueType::STRING || R.type == ValueType::STRING)) {
                return Value(L.toString() + R.toString());
            }

            uint32_t key = opKey(L.type, getOpCode(b->op), R.type);
            auto it = binaryMatrix.find(key);
            if (it != binaryMatrix.end()) return it->second(L, R);
            
            // Fallback (cho các kiểu tự nới lỏng cơ bản)
            if (b->op == "==") return Value(L.asFloat() == R.asFloat());
            if (b->op == "-") return Value(L.asFloat() - R.asFloat());
            if (b->op == "*") return Value(L.asFloat() * R.asFloat());
            if (b->op == "/") return Value(L.asFloat() / R.asFloat());
            
            throw std::runtime_error("Phep toan '" + b->op + "' khong hop le giua cac kieu du lieu.");
        }
    }
    return Value();
}