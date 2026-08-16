#pragma once
#include "ast.h"
#include "environment.h"
#include "value.h"
#include <vector>
#include <memory>

class Interpreter {
private:
    const std::vector<std::unique_ptr<Stmt>>& program;
    std::shared_ptr<Environment> environment;

public:
    explicit Interpreter(const std::vector<std::unique_ptr<Stmt>>& program);
    void run();
    
    void execute(const Stmt* stmt);
    void executeBlock(const std::vector<std::unique_ptr<Stmt>>& stmts);
    Value eval(const Expr* expr);
    
    std::shared_ptr<Environment> getEnv() const { return environment; }
};