#ifndef __PARSER_H__
#define __PARSER_H__

#include <stdbool.h>
#include "ast.h"
#include "scanner.h"

int parse(void);
void prog(void);
ASTnode* func_defn(void);
void type(void);
void match(int);
void ERRMSG(void);
void opt_formals(void);
void opt_var_decls(void);
ASTnode* opt_stmt_list(void);
ASTnode* opt_expr_list(void);
ASTnode* fn_call(void);
ASTnode* stmt(void);
void var_decl(void);
void id_list(void);
void formals(void);
ASTnode* arith_exp(void);
ASTnode* bool_exp(void);
ASTnode* expr_list(void);
ASTnode* assg_stmt(void);
ASTnode* return_stmt(void);
ASTnode* while_stmt(void);
ASTnode* if_stmt(void);
ASTnode* relop(void);
ASTnode* logical_op(void);
ASTnode* arith_exp_rest(ASTnode*);
ASTnode* expr1(void);
ASTnode* expr1_rest(ASTnode*);
ASTnode* expr2(void);
ASTnode* expr3(void);
ASTnode* bool1(void);
ASTnode* bool_exp_rest(ASTnode*);
ASTnode* bool1_rest(ASTnode*);
ASTnode* term(void);

void SNTXERR(void);

typedef struct SymbolTable {
	struct SymbolTable* prev_scope;
	struct Symbol* head;
} SymbolTable;

typedef struct Symbol {
	char* id;
	int num_args;
	bool is_func;
	struct Symbol* next;
	bool is_global;
	int offset;
} Symbol;

void add_symbol(char*, bool);
Symbol* add_temp_symbol(const char*);
int check_local_scope(char*, bool);
int check_global_scope(char*, bool);
void push_symbol_table(void);
void pop_symbol_table(void);
void update_arg_num(void);
void check_arg_num(ASTnode*, char*);
int get_num_args(Symbol*);

#endif  /* __PARSER_H__ */
