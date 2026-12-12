#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include "ast.h"
#include "codegen.h"

int tmp_count = 0;
extern char *cur_id;
extern SymbolTable *scope;

static int label_id = 0;

Quad *quad_ll = NULL;
Quad *quad_ll_tail = NULL;

static char *make_label(const char *prefix) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%s%d", prefix, label_id++);
    return cmm_strdup(buf);
}

static void emit_load(Operand *op, const char *reg) {
    if (op->operand_type == OPERAND_INTCONST) {
        printf("  li %s, %d\n", reg, op->val.iconst);
    } else if (op->val.st_ref->is_global) {
        printf("  lw %s, _%s\n", reg, op->val.st_ref->id);
    } else {
        printf("  lw %s, %d($fp)\n", reg, op->val.st_ref->offset);
    }
}

static void emit_store(Operand *op, const char *reg) {
    if (op->val.st_ref->is_global) {
        printf("  sw %s, _%s\n", reg, op->val.st_ref->id);
    } else {
        printf("  sw %s, %d($fp)\n", reg, op->val.st_ref->offset);
    }
}

void print_global(void) {
    printf(".align 2\n.data\n_%s: .space 4\n\n", cur_id);
}

void generate_println(void) {
    printf(".align 2\n.data\n_nl: .asciiz \"\\n\"\n\n.align 2\n.text\n_println:\n");
    printf("  li $v0, 1\n  lw $a0, 0($sp)\n  syscall\n  li $v0, 4\n  la $a0, _nl\n  syscall\n  jr $ra\n");
    printf(".globl main\nmain:\n  j _main\n\n");
}

void generate_mips(void) {
    Quad *cur_quad = quad_ll;
    while (cur_quad != NULL) {
        switch (cur_quad->op) {
            case GC_ENTER:
                print_3ac_comment(cur_quad);
                printf(".align 2\n.text\n_%s:\n", cur_quad->src1->val.st_ref->id);
                printf("  la $sp, -8($sp)\n");
                printf("  sw $fp, 4($sp)\n");
                printf("  sw $ra, 0($sp)\n");
                printf("  la $fp, 0($sp)\n");
                printf("  la $sp, %d($sp)\n", num_st_entries() * -4);
                break;

            case GC_ADD:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                emit_load(cur_quad->src2, "$t1");
                printf("  add $t0, $t0, $t1\n");
                emit_store(cur_quad->dest, "$t0");
                break;

            case GC_SUB:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                emit_load(cur_quad->src2, "$t1");
                printf("  sub $t0, $t0, $t1\n");
                emit_store(cur_quad->dest, "$t0");
                break;

            case GC_MULT:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                emit_load(cur_quad->src2, "$t1");
                printf("  mul $t0, $t0, $t1\n");
                emit_store(cur_quad->dest, "$t0");
                break;

            case GC_DIV:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                emit_load(cur_quad->src2, "$t1");
                printf("  div $t0, $t0, $t1\n");
                emit_store(cur_quad->dest, "$t0");
                break;

            case GC_UMINUS:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                printf("  neg $t0, $t0\n");
                emit_store(cur_quad->dest, "$t0");
                break;

            case GC_ASSG:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                emit_store(cur_quad->dest, "$t0");
                break;

            case GC_GT:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                emit_load(cur_quad->src2, "$t1");
                printf("  bgt $t0, $t1, _%s\n", cur_quad->label);
                break;

            case GC_EQ:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                emit_load(cur_quad->src2, "$t1");
                printf("  beq $t0, $t1, _%s\n", cur_quad->label);
                break;

            case GC_NE:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                emit_load(cur_quad->src2, "$t1");
                printf("  bne $t0, $t1, _%s\n", cur_quad->label);
                break;

            case GC_GE:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                emit_load(cur_quad->src2, "$t1");
                printf("  bge $t0, $t1, _%s\n", cur_quad->label);
                break;

            case GC_LE:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                emit_load(cur_quad->src2, "$t1");
                printf("  ble $t0, $t1, _%s\n", cur_quad->label);
                break;

            case GC_LT:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                emit_load(cur_quad->src2, "$t1");
                printf("  blt $t0, $t1, _%s\n", cur_quad->label);
                break;

            case GC_GOTO:
                print_3ac_comment(cur_quad);
                printf("  j _%s\n", cur_quad->label);
                break;

            case GC_LABEL:
                print_3ac_comment(cur_quad);
                printf("_%s:\n", cur_quad->label);
                break;

            case GC_PARAM:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                printf("  la $sp, -4($sp)\n");
                printf("  sw $t0, 0($sp)\n");
                break;

            case GC_CALL:
                print_3ac_comment(cur_quad);
                printf("  jal _%s\n", cur_quad->src1->val.st_ref->id);
                printf("  la $sp, %d($sp)\n", cur_quad->nargs * 4);
                break;

            case GC_RETRIEVE:
                print_3ac_comment(cur_quad);
                emit_store(cur_quad->dest, "$v0");
                break;

            case GC_LEAVE:
                print_3ac_comment(cur_quad);
                break;

            case GC_RETURN:
                print_3ac_comment(cur_quad);
                emit_load(cur_quad->src1, "$t0");
                printf("  add $v0, $zero, $t0\n");
                printf("  la $sp, 0($fp)\n");
                printf("  lw $ra, 0($sp)\n");
                printf("  lw $fp, 4($sp)\n");
                printf("  la $sp, 8($sp)\n");
                printf("  jr $ra\n");
                break;

            case GC_RETURN_VOID:
                print_3ac_comment(cur_quad);
                printf("  la $sp, 0($fp)\n");
                printf("  lw $ra, 0($sp)\n");
                printf("  lw $fp, 4($sp)\n");
                printf("  la $sp, 8($sp)\n");
                printf("  jr $ra\n");
                break;

            default:
                fprintf(stderr, "ERROR IN GENERATE_MIPS: UNKNOWN OP %d\n", cur_quad->op);
                exit(1);
        }

        cur_quad = cur_quad->next;
    }
}

int num_st_entries(void) {
    int count = 0;
    Symbol *cur_sym = scope->head;
    while (cur_sym != NULL) {
        count++;
        cur_sym = cur_sym->next;
    }
    return count;
}

void print_3ac_comment(Quad *cur_quad) {
    switch (cur_quad->op) {
        case GC_ENTER:
            printf("#enter %s\n", cur_quad->src1->val.st_ref->id);
            break;

        case GC_LABEL:
            printf("#label %s\n", cur_quad->label);
            break;

        case GC_GT:
            printf("#if %s > %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
            break;

        case GC_EQ:
            printf("#if %s == %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
            break;

        case GC_LT:
            printf("#if %s < %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
            break;

        case GC_NE:
            printf("#if %s != %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
            break;

        case GC_LE:
            printf("#if %s <= %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
            break;

        case GC_GE:
            printf("#if %s >= %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
            break;

        case GC_GOTO:
            printf("#goto %s\n", cur_quad->label);
            break;

        case GC_ADD:
            printf("#add %s = %s + %s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id);
            break;

        case GC_SUB:
            printf("#sub %s = %s - %s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id);
            break;

        case GC_MULT:
            printf("#mul %s = %s * %s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id);
            break;

        case GC_DIV:
            printf("#div %s = %s / %s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id);
            break;

        case GC_UMINUS:
            printf("#uminus %s = -%s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id);
            break;

        case GC_ASSG:
            if (cur_quad->src1->operand_type == OPERAND_ST_PTR) {
                printf("#assign %s = %s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id);
            } else if (cur_quad->src1->operand_type == OPERAND_INTCONST) {
                printf("#assign %s = %d\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.iconst);
            }
            break;

        case GC_CALL:
            printf("#call %s, %d\n", cur_quad->src1->val.st_ref->id, cur_quad->nargs);
            break;

        case GC_PARAM:
            printf("#param %s\n", cur_quad->src1->val.st_ref->id);
            break;

        case GC_LEAVE:
            printf("#leave %s\n", cur_quad->src1->val.st_ref->id);
            break;

        case GC_RETURN_VOID:
            printf("#return void\n");
            break;

        case GC_RETRIEVE:
            printf("#retrieve %s\n", cur_quad->dest->val.st_ref->id);
            break;

        case GC_RETURN:
            printf("#return %s\n", cur_quad->src1->val.st_ref->id);
            break;

        default:
            fprintf(stderr, "#ERROR IN PRINT_3AC COMMENT: UNKNOWN OP: %d\n", cur_quad->op);
            exit(1);
    }
}

void print_3ac(void) {
    Quad *cur_quad = quad_ll;
    while (cur_quad != NULL) {
        switch (cur_quad->op) {
            case GC_ENTER:
                printf("enter %s\n", cur_quad->src1->val.st_ref->id);
                break;

            case GC_ASSG:
                if (cur_quad->src1->operand_type == OPERAND_ST_PTR) {
                    printf("assign %s = %s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id);
                } else if (cur_quad->src1->operand_type == OPERAND_INTCONST) {
                    printf("assign %s = %d\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.iconst);
                }
                break;

            case GC_LABEL:
                printf("label %s\n", cur_quad->label);
                break;

            case GC_GOTO:
                printf("goto %s\n", cur_quad->label);
                break;

            case GC_LE:
                printf("if %s <= %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
                break;

            case GC_NE:
                printf("if %s != %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
                break;

            case GC_GE:
                printf("if %s >= %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
                break;

            case GC_GT:
                printf("if %s > %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
                break;

            case GC_EQ:
                printf("if %s == %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
                break;

            case GC_LT:
                printf("if %s < %s, goto %s\n", cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id, cur_quad->label);
                break;

            case GC_CALL:
                printf("call %s, %d\n", cur_quad->src1->val.st_ref->id, cur_quad->nargs);
                break;

            case GC_PARAM:
                printf("param %s\n", cur_quad->src1->val.st_ref->id);
                break;

            case GC_LEAVE:
                printf("leave %s\n", cur_quad->src1->val.st_ref->id);
                break;

            case GC_RETURN:
                printf("return %s\n", cur_quad->src1->val.st_ref->id);
                break;

            case GC_RETURN_VOID:
                printf("return void\n\n");
                break;

            case GC_RETRIEVE:
                printf("retrieve %s\n", cur_quad->dest->val.st_ref->id);
                break;

            case GC_ADD:
                printf("add %s, %s, %s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id);
                break;

            case GC_SUB:
                printf("sub %s, %s, %s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id);
                break;

            case GC_MULT:
                printf("mul %s, %s, %s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id);
                break;

            case GC_DIV:
                printf("div %s, %s, %s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id, cur_quad->src2->val.st_ref->id);
                break;

            case GC_UMINUS:
                printf("uminus %s, -%s\n", cur_quad->dest->val.st_ref->id, cur_quad->src1->val.st_ref->id);
                break;

            default:
                fprintf(stderr, "ERROR IN PRINT_3AC: UNKNOWN OP: %d\n", cur_quad->op);
                exit(1);
        }
        cur_quad = cur_quad->next;
    }
}

static void eval_expr_list(ASTnode *list_node) {
    if (list_node == NULL) {
        return;
    }
    create_3ac(list_node->child0);
    eval_expr_list(list_node->child1);
}

static void push_expr_list_params(ASTnode *list_node) {
    if (list_node == NULL) {
        return;
    }
    /* Push right-to-left so leftmost argument is at 0($sp) / 8($fp) */
    push_expr_list_params(list_node->child1);
    Operand *arg_op = make_operand(OPERAND_ST_PTR, list_node->child0->place, 0);
    Quad *param_quad = newinstr(GC_PARAM, arg_op, NULL, NULL);
    append_quad(param_quad);
}

void create_params_3ac(ASTnode *cur_node) {
    if (cur_node == NULL) {
        return;
    }
    eval_expr_list(cur_node);
    push_expr_list_params(cur_node);
}

void create_3ac(ASTnode *cur_node) {
    Quad *this_quad;
    if (cur_node == NULL) {
        return;
    }

    switch (cur_node->node_type) {
        case FUNC_DEF: {
            Operand *funcdef_operand = make_operand(OPERAND_ST_PTR, cur_node->st_ref, 0);
            this_quad = newinstr(GC_ENTER, funcdef_operand, NULL, NULL);
            this_quad->nargs = get_num_args(cur_node->st_ref);
            append_quad(this_quad);
            create_3ac(cur_node->child0);
            break;
        }

        case STMT_LIST:
            create_3ac(cur_node->child0);
            create_3ac(cur_node->child1);
            break;

        case ASSG: {
            create_3ac(cur_node->child1);
            create_3ac(cur_node->child0);
            Operand *lhs = make_operand(OPERAND_ST_PTR, cur_node->child0->place, 0);
            Operand *rhs = make_operand(OPERAND_ST_PTR, cur_node->child1->place, 0);
            this_quad = newinstr(GC_ASSG, rhs, NULL, lhs);
            append_quad(this_quad);
            break;
        }

        case UMINUS: {
            create_3ac(cur_node->child0);
            Symbol *uminus_tmp = create_tmp();
            cur_node->place = uminus_tmp;
            Operand *uminus_dst = make_operand(OPERAND_ST_PTR, uminus_tmp, 0);
            Operand *uminus_src = make_operand(OPERAND_ST_PTR, cur_node->child0->place, 0);
            this_quad = newinstr(GC_UMINUS, uminus_src, NULL, uminus_dst);
            append_quad(this_quad);
            break;
        }

        case MUL: {
            create_3ac(cur_node->child0);
            create_3ac(cur_node->child1);
            Symbol *mul_dest = create_tmp();
            cur_node->place = mul_dest;
            Operand *mul_dest_operand = make_operand(OPERAND_ST_PTR, mul_dest, 0);
            Operand *mul_lhs = make_operand(OPERAND_ST_PTR, cur_node->child0->place, 0);
            Operand *mul_rhs = make_operand(OPERAND_ST_PTR, cur_node->child1->place, 0);
            this_quad = newinstr(GC_MULT, mul_lhs, mul_rhs, mul_dest_operand);
            append_quad(this_quad);
            break;
        }

        case DIV: {
            create_3ac(cur_node->child0);
            create_3ac(cur_node->child1);
            Symbol *div_dest = create_tmp();
            cur_node->place = div_dest;
            Operand *div_dest_operand = make_operand(OPERAND_ST_PTR, div_dest, 0);
            Operand *div_lhs = make_operand(OPERAND_ST_PTR, cur_node->child0->place, 0);
            Operand *div_rhs = make_operand(OPERAND_ST_PTR, cur_node->child1->place, 0);
            this_quad = newinstr(GC_DIV, div_lhs, div_rhs, div_dest_operand);
            append_quad(this_quad);
            break;
        }

        case ADD: {
            create_3ac(cur_node->child0);
            create_3ac(cur_node->child1);
            Symbol *add_dest = create_tmp();
            cur_node->place = add_dest;
            Operand *add_dest_operand = make_operand(OPERAND_ST_PTR, add_dest, 0);
            Operand *add_lhs = make_operand(OPERAND_ST_PTR, cur_node->child0->place, 0);
            Operand *add_rhs = make_operand(OPERAND_ST_PTR, cur_node->child1->place, 0);
            this_quad = newinstr(GC_ADD, add_lhs, add_rhs, add_dest_operand);
            append_quad(this_quad);
            break;
        }

        case SUB: {
            create_3ac(cur_node->child0);
            create_3ac(cur_node->child1);
            Symbol *sub_dest = create_tmp();
            cur_node->place = sub_dest;
            Operand *sub_dest_operand = make_operand(OPERAND_ST_PTR, sub_dest, 0);
            Operand *sub_lhs = make_operand(OPERAND_ST_PTR, cur_node->child0->place, 0);
            Operand *sub_rhs = make_operand(OPERAND_ST_PTR, cur_node->child1->place, 0);
            this_quad = newinstr(GC_SUB, sub_lhs, sub_rhs, sub_dest_operand);
            append_quad(this_quad);
            break;
        }

        case FUNC_CALL: {
            create_params_3ac(cur_node->child0);
            Operand *func_ref = make_operand(OPERAND_ST_PTR, cur_node->st_ref, 0);
            this_quad = newinstr(GC_CALL, func_ref, NULL, NULL);
            this_quad->nargs = get_num_args(cur_node->st_ref);
            append_quad(this_quad);

            Symbol *v0_val = create_tmp();
            cur_node->place = v0_val;
            Operand *v0 = make_operand(OPERAND_ST_PTR, v0_val, 0);
            this_quad = newinstr(GC_RETRIEVE, NULL, NULL, v0);
            append_quad(this_quad);
            break;
        }

        case RETURN: {
            if (cur_node->child0 == NULL) {
                this_quad = newinstr(GC_RETURN_VOID, NULL, NULL, NULL);
                append_quad(this_quad);
            } else {
                create_3ac(cur_node->child0);
                Operand *ret_val_operand = make_operand(OPERAND_ST_PTR, cur_node->child0->place, 0);
                this_quad = newinstr(GC_RETURN, ret_val_operand, NULL, NULL);
                append_quad(this_quad);
            }
            break;
        }

        case EXPR_LIST:
            create_3ac(cur_node->child0);
            create_3ac(cur_node->child1);
            break;

        case IF:
            create_if_3ac(cur_node);
            break;

        case WHILE:
            create_while_3ac(cur_node);
            break;

        case INTCONST: {
            Symbol *tmp_stref = create_tmp();
            cur_node->place = tmp_stref;
            Operand *int_operand = make_operand(OPERAND_INTCONST, NULL, cur_node->int_const_val);
            Operand *new_tmp = make_operand(OPERAND_ST_PTR, tmp_stref, 0);
            Quad *new_temp_instr = newinstr(GC_ASSG, int_operand, NULL, new_tmp);
            append_quad(new_temp_instr);
            break;
        }

        case IDENTIFIER:
            cur_node->place = cur_node->st_ref;
            break;

        default:
            fprintf(stderr, "ERROR IN CREATE_3AC: UNKNOWN NODE TYPE: %d\n", cur_node->node_type);
            exit(1);
    }

    if (cur_node->node_type == FUNC_DEF) {
        Operand *func_ref = make_operand(OPERAND_ST_PTR, cur_node->st_ref, 0);
        Quad *leave_quad = newinstr(GC_LEAVE, func_ref, NULL, NULL);
        append_quad(leave_quad);

        // implicit return
        Operand *implicit_return = make_operand(OPERAND_ST_PTR, cur_node->st_ref, 0);
        Quad *ret_void = newinstr(GC_RETURN_VOID, implicit_return, NULL, NULL);
        append_quad(ret_void);

        int offset = -4;
        Symbol *cur_symbol = scope->head;
        while (cur_symbol != NULL) {
            cur_symbol->offset = offset;
            offset -= 4;
            cur_symbol = cur_symbol->next;
        }

        offset = 8;
        for (int i = 1; i <= cur_node->nargs; i++) {
            cur_node->arg_list[i]->offset = offset;
            offset += 4;
        }
    }
}

void create_bool_3ac(ASTnode *expr, const char *true_label, const char *false_label) {
    if (expr == NULL) {
        return;
    }

    switch (expr->node_type) {
        case AND: {
            /* Short-circuit AND: if left is false, skip right and jump to false_label */
            char *mid_label = make_label("AND");
            create_bool_3ac(expr->child0, mid_label, false_label);

            Quad *mid_quad = newinstr(GC_LABEL, NULL, NULL, NULL);
            mid_quad->label = cmm_strdup(mid_label);
            append_quad(mid_quad);

            create_bool_3ac(expr->child1, true_label, false_label);
            free(mid_label);
            break;
        }

        case OR: {
            /* Short-circuit OR: if left is true, skip right and jump to true_label */
            char *mid_label = make_label("OR");
            create_bool_3ac(expr->child0, true_label, mid_label);

            Quad *mid_quad = newinstr(GC_LABEL, NULL, NULL, NULL);
            mid_quad->label = cmm_strdup(mid_label);
            append_quad(mid_quad);

            create_bool_3ac(expr->child1, true_label, false_label);
            free(mid_label);
            break;
        }

        case GT:
        case GE:
        case LT:
        case LE:
        case EQ:
        case NE: {
            OpType op;
            switch (expr->node_type) {
                case GT: op = GC_GT; break;
                case GE: op = GC_GE; break;
                case LT: op = GC_LT; break;
                case LE: op = GC_LE; break;
                case EQ: op = GC_EQ; break;
                case NE: op = GC_NE; break;
                default: op = GC_EQ; break;
            }
            create_3ac(expr->child0);
            create_3ac(expr->child1);

            Operand *lhs = make_operand(OPERAND_ST_PTR, expr->child0->place, 0);
            Operand *rhs = make_operand(OPERAND_ST_PTR, expr->child1->place, 0);
            Quad *relop_quad = newinstr(op, lhs, rhs, NULL);
            relop_quad->label = cmm_strdup(true_label);
            append_quad(relop_quad);

            Quad *false_jump = newinstr(GC_GOTO, NULL, NULL, NULL);
            false_jump->label = cmm_strdup(false_label);
            append_quad(false_jump);
            break;
        }

        default:
            fprintf(stderr, "ERROR IN CREATE_BOOL_3AC: UNKNOWN BOOLEAN NODE TYPE: %d\n", expr->node_type);
            exit(1);
    }
}

void create_if_3ac(ASTnode *cur_node) {
    char *true_label = make_label("TRUE");
    char *after_label = make_label("AFTER");

    if (cur_node->child2 == NULL) {
        /* if (cond) then_stmt */
        create_bool_3ac(cur_node->child0, true_label, after_label);

        Quad *true_label_quad = newinstr(GC_LABEL, NULL, NULL, NULL);
        true_label_quad->label = cmm_strdup(true_label);
        append_quad(true_label_quad);

        create_3ac(cur_node->child1);

        Quad *after_label_quad = newinstr(GC_LABEL, NULL, NULL, NULL);
        after_label_quad->label = cmm_strdup(after_label);
        append_quad(after_label_quad);
    } else {
        /* if (cond) then_stmt else else_stmt */
        char *else_label = make_label("ELSE");
        create_bool_3ac(cur_node->child0, true_label, else_label);

        Quad *true_label_quad = newinstr(GC_LABEL, NULL, NULL, NULL);
        true_label_quad->label = cmm_strdup(true_label);
        append_quad(true_label_quad);

        create_3ac(cur_node->child1);

        Quad *jump_after_quad = newinstr(GC_GOTO, NULL, NULL, NULL);
        jump_after_quad->label = cmm_strdup(after_label);
        append_quad(jump_after_quad);

        Quad *else_label_quad = newinstr(GC_LABEL, NULL, NULL, NULL);
        else_label_quad->label = cmm_strdup(else_label);
        append_quad(else_label_quad);

        create_3ac(cur_node->child2);

        Quad *after_label_quad = newinstr(GC_LABEL, NULL, NULL, NULL);
        after_label_quad->label = cmm_strdup(after_label);
        append_quad(after_label_quad);

        free(else_label);
    }

    free(true_label);
    free(after_label);
}

void create_while_3ac(ASTnode *cur_node) {
    char *top_label = make_label("WHILE");
    char *body_label = make_label("WHILEBODY");
    char *done_label = make_label("WHILEDONE");

    Quad *top_label_quad = newinstr(GC_LABEL, NULL, NULL, NULL);
    top_label_quad->label = cmm_strdup(top_label);
    append_quad(top_label_quad);

    create_bool_3ac(cur_node->child0, body_label, done_label);

    Quad *body_label_quad = newinstr(GC_LABEL, NULL, NULL, NULL);
    body_label_quad->label = cmm_strdup(body_label);
    append_quad(body_label_quad);

    create_3ac(cur_node->child1);

    Quad *loop_back_quad = newinstr(GC_GOTO, NULL, NULL, NULL);
    loop_back_quad->label = cmm_strdup(top_label);
    append_quad(loop_back_quad);

    Quad *done_label_quad = newinstr(GC_LABEL, NULL, NULL, NULL);
    done_label_quad->label = cmm_strdup(done_label);
    append_quad(done_label_quad);

    free(top_label);
    free(body_label);
    free(done_label);
}

Symbol *create_tmp(void) {
    char tmp_id[32];
    snprintf(tmp_id, sizeof(tmp_id), "_tmp%d", tmp_count++);
    return add_temp_symbol(tmp_id);
}

Operand *make_operand(OperandType optype, Symbol *st_ref, int val) {
    Operand *new_operand = (Operand *)calloc(1, sizeof(Operand));
    if (new_operand == NULL) {
        fprintf(stderr, "ERROR: Out of memory\n");
        exit(1);
    }
    new_operand->operand_type = optype;
    if (optype == OPERAND_INTCONST) {
        new_operand->val.iconst = val;
    } else if (optype == OPERAND_ST_PTR) {
        new_operand->val.st_ref = st_ref;
    }
    return new_operand;
}

Quad *newinstr(OpType op, Operand *src1, Operand *src2, Operand *dest) {
    Quad *new_instr = (Quad *)calloc(1, sizeof(Quad));
    if (new_instr == NULL) {
        fprintf(stderr, "ERROR: Out of memory\n");
        exit(1);
    }
    new_instr->op = op;
    new_instr->src1 = src1;
    new_instr->src2 = src2;
    new_instr->dest = dest;
    return new_instr;
}

void append_quad(Quad *new_quad) {
    if (quad_ll == NULL) {
        quad_ll = new_quad;
        quad_ll_tail = new_quad;
    } else {
        quad_ll_tail->next = new_quad;
        quad_ll_tail = new_quad;
    }
}

void free_quads(void) {
    Quad *cur = quad_ll;
    while (cur != NULL) {
        Quad *next = cur->next;
        free(cur->src1);
        free(cur->src2);
        free(cur->dest);
        free(cur->label);
        free(cur);
        cur = next;
    }
    quad_ll = NULL;
    quad_ll_tail = NULL;
}
