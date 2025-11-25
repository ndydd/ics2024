/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <isa.h>

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>
#include <memory/vaddr.h>

enum {
  TK_NOTYPE = 256, 
  TK_EQ,
  TK_GEQ,           //>=
  TK_G,             //greater  >
  TK_NOTEQ,         // not equal !=
  TK_ANDAND,        //&&
  TK_OROR,          //||
  TK_NUM,           // decimal number
  TK_HEX,           // hex 0x...
  TK_NEG,   // unary minus
  TK_REG,           // register: $eax
  TK_POINTER,
  TK_LPAREN,        // '('
  TK_RPAREN,        // ')'
  TK_AND,           //&
  TK_OR,            //|
  TK_XOR,           //^
  TK_PLUS = '+',
  TK_MINUS = '-',
  TK_MUL = '*',
  TK_DIV = '/',

  /* TODO: Add more token types */

};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},     // spaces
  {"\\+", TK_PLUS},
  {"-",  TK_MINUS},
  {"\\*", TK_MUL},
  {"/", TK_DIV},
  {"\\(", TK_LPAREN},
  {"\\)", TK_RPAREN},
  {"\\$[a-zA-Z][a-zA-Z0-9]*", TK_REG},   // $eax, $pc
  {"0[xX][0-9a-fA-F]+", TK_HEX},
  {"[0-9]+", TK_NUM},                   // decimal number
  {"==", TK_EQ},
  {">=", TK_GEQ},           //>=
  {">", TK_G},             //greater  >
  {"!=", TK_NOTEQ},         // not equal !=
  {"&&", TK_ANDAND},        //&&
  {"\\|\\|", TK_OROR},          //|| 
  {"\\&", TK_AND},  
  {"\\|", TK_OR},
  {"\\^", TK_XOR},
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

static word_t eval(int p, int q, bool *success);
static int find_main_op(int p, int q, bool *success);

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[32] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        // Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
        //     i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
          case TK_NOTYPE:
            break;   // ignore spaces

          case TK_NUM:
            tokens[nr_token].type = TK_NUM;
            strncpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0';
            nr_token ++;
            break;

          case TK_REG:
            tokens[nr_token].type = TK_REG;
            strncpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0';
            nr_token ++;
            break;
          case TK_HEX:
            tokens[nr_token].type = TK_HEX;
            strncpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0';
            nr_token++;
            break;
          case TK_MINUS:
            // 判断是不是 unary minus（负号）
            if (nr_token == 0 ||
                (tokens[nr_token-1].type != TK_NUM &&
                tokens[nr_token-1].type != TK_HEX &&
                tokens[nr_token-1].type != TK_REG &&
                tokens[nr_token-1].type != TK_RPAREN)) {

              tokens[nr_token].type = TK_NEG;   // 一元负号
            } 
            else {
              tokens[nr_token].type = TK_MINUS; // 二元减法
            }
            tokens[nr_token].str[0] = '\0';
            nr_token++;
            break;
          case TK_MUL:
            // 判断是不是 
            if (nr_token == 0 ||
                (tokens[nr_token-1].type != TK_NUM &&
                tokens[nr_token-1].type != TK_HEX &&
                tokens[nr_token-1].type != TK_REG &&
                tokens[nr_token-1].type != TK_RPAREN)) {

              tokens[nr_token].type = TK_POINTER;   // 一元指针
            } 
            else {
              tokens[nr_token].type = TK_MUL; // 二元乘法
            }
            tokens[nr_token].str[0] = '\0';
            nr_token++;
            break;

          default:
            tokens[nr_token].type = rules[i].token_type;
            tokens[nr_token].str[0] = '\0';
            nr_token ++;
            break;
          }

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}

static bool check_parentheses(int p, int q) {
  if (tokens[p].type != TK_LPAREN || tokens[q].type != TK_RPAREN)
    return false;

  int balance = 0;
  for (int i = p+1; i < q; i++) {
    if (tokens[i].type == TK_LPAREN) balance++;
    else if (tokens[i].type == TK_RPAREN) balance--;
    if (balance < 0) return false;
  }

  return (balance == 0);
}

static int precedence(int type) {
  switch (type) {
    case TK_EQ:     return 2;
    case TK_GEQ:    return 2;         //>=
    case TK_G:      return 2;         //greater  >
    case TK_NOTEQ:  return 2;        // not equal !=
    case TK_ANDAND: return 1;       //&&
    case TK_OROR:   return 1; 
    case TK_PLUS:
    case TK_MINUS:  return 3;
    case TK_MUL:    return 4;
    case TK_AND:    return 4;       //&
    case TK_OR:     return 4;        //|
    case TK_XOR:    return 4;
    case TK_DIV:    return 4;
    case TK_NEG:    return 5; 
    case TK_POINTER:return 6; 
    default: return 100; // highest means not operator
  }
}

static int find_main_op(int p, int q, bool *success) {
  int main_op = -1;
  int min_pri = 100;
  int balance = 0;

  for (int i = p; i <= q; i++) {
    int type = tokens[i].type;

    if (type == TK_LPAREN) balance++;
    else if (type == TK_RPAREN) balance--;
    else if (balance == 0) {
      int pri = precedence(type);
      if (pri <= min_pri) {
        min_pri = pri;
        main_op = i;
      }
    }
  }
  return main_op;
}

static word_t eval(int p, int q, bool *success) {
  if (p > q) {
    *success = false;
    return 0;
  }

  // 单一 token
  if (p == q) {
    if (tokens[p].type == TK_NUM) {
      return strtoul(tokens[p].str, NULL, 10);
    }
    else if (tokens[p].type == TK_HEX) {
      return strtoul(tokens[p].str, NULL, 16);
    }
    else if (tokens[p].type == TK_REG) {
      bool ok;
      word_t val = isa_reg_str2val(tokens[p].str + 1, &ok);
      if (!ok) *success = false;
      return val;
    }
    else {
      *success = false;
      return 0;
    }
  }

  // 括号包裹
  if (check_parentheses(p, q)) {
    return eval(p+1, q-1, success);
  }

  // 寻找主运算符
  int op = find_main_op(p, q, success);
  if (op < 0) {
    *success = false;
    return 0;
  }

  if (tokens[op].type == TK_NEG){
    word_t val = eval(op + 1, q, success);
    return -val;
  }
  
  if (tokens[op].type == TK_POINTER){
    word_t val = eval(op + 1, q, success);
    return vaddr_read(val, 4);
  }
    
  word_t val1 = eval(p, op - 1, success);
  word_t val2 = eval(op + 1, q, success);

  switch (tokens[op].type) {
    case TK_PLUS: return val1 + val2;
    case TK_MINUS: return val1 - val2;
    case TK_MUL: return val1 * val2;
    case TK_DIV: return val1 / val2;
    case TK_AND:    return val1 & val2;       //&
    case TK_OR:     return val1 | val2;        //|
    case TK_XOR:    return val1 ^ val2;
    case TK_EQ:  return val1 == val2;
    case TK_GEQ:    return val1 >= val2;        //>=
    case TK_G:      return val1 > val2;         //greater  >
    case TK_NOTEQ:  return val1 != val2;       // not equal !=
    case TK_ANDAND: return val1 && val2;       //&&
    case TK_OROR:   return val1 || val2; 
  }

  *success = false;
  return 0;
}



word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  return eval(0, nr_token - 1, success);
}
