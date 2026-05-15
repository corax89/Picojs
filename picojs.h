/*
 * PicoJS — Header-only miniature JavaScript interpreter
 * Usage:
 *   #define PICOJS_IMPLEMENTATION
 *   #include "picojs.h"
 * API:
 *   picojs_init()            — create global scope
 *   picojs_exec(code)        — execute JS code (string), 0 = ok
 *   picojs_exec_safe(code)   — execute with error recovery, 0 = ok, -1 = error
 *   picojs_last_error()      — last error message (after picojs_exec_safe)
 *   picojs_last_result()     — last expression result value
 *   picojs_register(name,fn) — register native function
 *   picojs_cleanup()         — GC and free memory
 * Native functions:
 *   typedef picojs_val (*picojs_native_fn)(int argc, picojs_val *argv);
 * Value helpers:
 *   picojs_num() / picojs_str() / picojs_bool() / picojs_null() / picojs_undef()
 *   picojs_to_num() / picojs_to_str()
 *   picojs_is_num() / picojs_is_str() / picojs_is_bool() / picojs_is_obj() / ...
 */
#ifndef PICOJS_H
#define PICOJS_H
#include <stdint.h>
#ifdef __AVR__
/* On AVR: skip <stdio.h> entirely to avoid linking printf (~1.5 KB flash) */
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <setjmp.h>
#include <avr/pgmspace.h>
#else
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <setjmp.h>
#endif

/* strdup is POSIX, not standard C/C99/C11 — declare for strict modes and AVR-GCC */
#if __STDC_VERSION__ >= 201112L && !defined(__AVR__)
#define _POSIX_C_SOURCE 200809L
#endif

#ifndef __AVR__
#if defined(__cplusplus)
extern "C" {
#endif
#if !defined(strdup)
char *strdup(const char *);
#endif
#if defined(__cplusplus)
}
#endif
#endif

/* ===== Public types ===== */
typedef struct picojs_obj picojs_obj;
typedef struct picojs_scope picojs_scope;
typedef struct picojs_ast picojs_ast;
typedef struct picojs_val picojs_val;
enum {
    PICOJS_NUM, PICOJS_BOOL, PICOJS_STR, PICOJS_OBJ, PICOJS_NULL, PICOJS_UNDEF
};
struct picojs_val {
    int t;
    union { double n; char *s; picojs_obj *o; };
    int ret;
};
typedef picojs_val (*picojs_native_fn)(int argc, picojs_val *argv);

/* ===== Public API ===== */
#ifdef __cplusplus
extern "C" {
#endif
void picojs_init(void);
int  picojs_exec(const char *code);
int  picojs_exec_safe(const char *code);
const char *picojs_last_error(void);
picojs_val picojs_last_result(void);
void picojs_register(const char *name, picojs_native_fn fn);
void picojs_cleanup(void);
picojs_val picojs_num(double d);
picojs_val picojs_str(const char *s);
picojs_val picojs_bool(int b);
picojs_val picojs_null(void);
picojs_val picojs_undef(void);
int picojs_is_num(picojs_val v);
int picojs_is_str(picojs_val v);
int picojs_is_bool(picojs_val v);
int picojs_is_obj(picojs_val v);
int picojs_is_null(picojs_val v);
int picojs_is_undef(picojs_val v);
double    picojs_to_num(picojs_val v);
const char *picojs_to_str(picojs_val v);

#ifdef __cplusplus
}
#endif
/* ===== Implementation ===== */
#ifdef PICOJS_IMPLEMENTATION
/* C++ compatibility: explicit casts for malloc/calloc/realloc/strdup */
#ifdef __cplusplus
#define _M(t,s) ((t)malloc((s)))
#define _C(t)   ((t*)calloc(1,sizeof(t)))
#define _R(t,p,s) ((t)realloc((p),(s)))
#define _DUP(s)  ((char*)strdup(s))
#else
#define _M(t,s) (malloc((s)))
#define _C(t)   (calloc(1,sizeof(t)))
#define _R(t,p,s) (realloc((p),(s)))
#define _DUP(s)  (strdup(s))
#endif

enum { T_NUM=256,T_STR,T_ID,T_VAR,T_LET,T_CONST,T_IF,T_ELSE,T_WHILE,T_FOR,
       T_FUNC,T_RET,T_THIS,T_TRUE,T_FALSE,T_NULL,T_UND,
       T_EQ,T_NE,T_LE,T_GE,T_AND,T_OR,
       T_BAND,T_BOR,T_XOR,T_SHL,T_SHR,T_USHR,T_PP,T_MM,T_EOF=0 };
enum { N_NUM,N_STR,N_ID,N_BIN,N_UN,N_ASS,N_IF,N_WH,N_FOR,N_FN,N_CALL,N_RET,
       N_BLK,N_VAR,N_MEM,N_IDX,N_OBJ,N_ARR,N_THIS,N_NULL,N_UND,
       N_BOOL,N_PFX };

struct picojs_obj {
    int ot; picojs_obj *pr; int mk;
    union {
        struct { char **k; picojs_val *v; int n; } ob;
        struct { picojs_val *a; int l; } ar;
        struct { char **p; int np; picojs_ast *b; picojs_scope *e;
                 picojs_obj *pt; int nat; picojs_native_fn fn; } f;
    };
};

struct picojs_scope {
    picojs_scope *up; char **kn; picojs_val *vl; int n; int mk;
};

struct picojs_ast {
    int t;
    union { double n; char *s;
        struct { int op; picojs_ast *l,*r; } bin;
        struct { int op; picojs_ast *a; } un;
        struct { picojs_ast *l,*r; } ass;
        struct { picojs_ast *c,*t,*e; } iff;
        struct { picojs_ast *c,*b; } wh;
        struct { picojs_ast *i,*c,*s,*b; } fr;
        struct { char **p; int np; picojs_ast *b; } fn;
        struct { picojs_ast *f; picojs_ast **a; int na; } call;
        struct { picojs_ast *v; } ret;
        struct { picojs_ast **s; int ns; } blk;
        struct { char *n; picojs_ast *i; int k; } vr;
        struct { picojs_ast *o; char *m; } mem;
        struct { picojs_ast *o,*i; } idx;
        struct { char **k; picojs_ast **v; int n; } ob;
        struct { picojs_ast **a; int n; } ar;
    };
};

/* ----- Global state ----- */
static char *picojs_src;
static int   picojs_pos, picojs_tk;
static char *picojs_ts;
static double picojs_tn;
static picojs_scope *picojs_glb;
static picojs_val picojs_UND, picojs_NUL;
static jmp_buf picojs_jb;
static int picojs_use_jb = 0;
/* Error message buffer — accessible via picojs_last_error() */
static char picojs_err_buf[24];
/* Last expression result — accessible via picojs_last_result() */
static picojs_val picojs_last_val;

/*
 * _ERRS(): on AVR wraps string literal in PSTR() so it lives in flash only.
 * On other platforms, passes through as-is.
 * Must be used with _err() — never as a general-purpose pointer.
 */
#ifdef __AVR__
#define _ERRS(s) (PSTR(s))
#else
#define _ERRS(s) (s)
#endif

static void _err(const char *msg) {
    /* Save error message for retrieval by picojs_last_error() */
    int i = 0;
#ifdef __AVR__
    /* msg is a PROGMEM pointer (from _ERRS) — read byte-by-byte */
    char c;
    while (i < 23) {
        c = (char)pgm_read_byte(&(msg[i]));
        if (!c) break;
        picojs_err_buf[i] = c;
        i++;
    }
#else
    while (i < 23 && msg[i]) { picojs_err_buf[i] = msg[i]; i++; }
#endif
    picojs_err_buf[i] = '\0';
#ifndef __AVR__
    fprintf(stderr, "picojs: %s\n", msg);
#endif
    if (picojs_use_jb) longjmp(picojs_jb, 1);
#ifndef __AVR__
    exit(1);
#else
    while(1); /* trap on AVR */
#endif
}

/* ----- GC ----- */
/* Compact: 6 bytes on AVR (was 8 with padding between char m and pointer n) */
typedef struct picojs_gc { void *p; struct picojs_gc *n; uint8_t t; uint8_t m; } picojs_gc;
static picojs_gc *picojs_gl;
static void *picojs_gr[1];
static int picojs_gn, picojs_gct;
#define _GCR(x,gc_type) do{picojs_gc*_g=_M(picojs_gc*,sizeof(picojs_gc));\
    if(!_g)_oom();_g->p=x;_g->t=gc_type;_g->m=0;_g->n=picojs_gl;picojs_gl=_g;}while(0)
#define _GA(x) _GCR(x,0)
#define _GO(x) _GCR(x,1)
#define _GS(x) _GCR(x,2)
#define _GT(x) _GCR(x,3)
#define _GR(x) do{if(picojs_gn<1)picojs_gr[picojs_gn++]=x;}while(0)
#define _GM(x,y) for(picojs_gc*_g=picojs_gl;_g;_g=_g->n)\
    if(_g->p==x&&!_g->m&&_g->t==y){_g->m=1;break;}
#define _GS3(x) _GM(x,3)
#define _NEW(t) (picojs_gct++,_C(t))

static void _mo(picojs_obj*);
static void _ms(picojs_scope*);

static void _ma(picojs_ast*a) {
    if(!a) return; _GM(a,0);
    switch(a->t) {
    case N_STR: if(a->s) _GS3(a->s); break;
    case N_ID: if(a->s) _GS3(a->s); break;
    case N_BIN: _ma(a->bin.l); _ma(a->bin.r); break;
    case N_UN: case N_PFX: _ma(a->un.a); break;
    case N_ASS: _ma(a->ass.l); _ma(a->ass.r); break;
    case N_IF: _ma(a->iff.c); _ma(a->iff.t); if(a->iff.e) _ma(a->iff.e); break;
    case N_WH: _ma(a->wh.c); _ma(a->wh.b); break;
    case N_FOR: if(a->fr.i)_ma(a->fr.i); if(a->fr.c)_ma(a->fr.c);
                if(a->fr.s)_ma(a->fr.s); _ma(a->fr.b); break;
    case N_FN: for(int i=0;i<a->fn.np;i++) _GS3(a->fn.p[i]);
               _ma(a->fn.b); break;
    case N_CALL: _ma(a->call.f);
        for(int i=0;i<a->call.na;i++) _ma(a->call.a[i]); break;
    case N_RET: if(a->ret.v) _ma(a->ret.v); break;
    case N_BLK: for(int i=0;i<a->blk.ns;i++) _ma(a->blk.s[i]); break;
    case N_VAR: _GS3(a->vr.n); if(a->vr.i) _ma(a->vr.i); break;
    case N_MEM: _ma(a->mem.o); _GS3(a->mem.m); break;
    case N_IDX: _ma(a->idx.o); _ma(a->idx.i); break;
    case N_OBJ: for(int i=0;i<a->ob.n;i++){
        _GS3(a->ob.k[i]); _ma(a->ob.v[i]);} break;
    case N_ARR: for(int i=0;i<a->ar.n;i++) _ma(a->ar.a[i]); break;
    }
}

static void _mv(picojs_val*v) {
    if(!v) return;
    if(v->t==PICOJS_STR&&v->s) _GS3(v->s);
    if(v->t==PICOJS_OBJ&&v->o) _mo(v->o);
}

static void _mo(picojs_obj*o) {
    if(!o||o->mk) return; o->mk=1; _GM(o,1);
    if(o->pr) _mo(o->pr);
    if(o->ot==0) { for(int i=0;i<o->ob.n;i++){
        _GS3(o->ob.k[i]); _mv(&o->ob.v[i]);}
    } else if(o->ot==1) { for(int i=0;i<o->ar.l;i++) _mv(&o->ar.a[i]);
    } else if(o->ot==2) {
        for(int i=0;i<o->f.np;i++) _GS3(o->f.p[i]);
        if(o->f.b) _ma(o->f.b); if(o->f.e) _ms(o->f.e); if(o->f.pt) _mo(o->f.pt);
    }
}

static void _ms(picojs_scope*s) {
    if(!s||s->mk) return; s->mk=1; _GM(s,2);
    if(s->up) _ms(s->up);
    for(int i=0;i<s->n;i++){ _GS3(s->kn[i]); _mv(&s->vl[i]); }
}

static void _clr(picojs_obj*o) {
    if(!o||!o->mk) return; o->mk=0;
    if(o->pr) _clr(o->pr);
    if(o->ot==2) {
        if(o->f.e){picojs_scope*s=o->f.e;s->mk=0;if(s->up)s->up->mk=0;}
        if(o->f.pt) _clr(o->f.pt);
    }
}

static void _clrS(picojs_scope*s) {
    if(!s||!s->mk) return; s->mk=0; if(s->up) _clrS(s->up);
}

static void _gc(void) {
    picojs_gc *_g;
    for(_g=picojs_gl;_g;_g=_g->n) _g->m=0;
    for(_g=picojs_gl;_g;_g=_g->n){
        if(_g->t==1) _clr((picojs_obj*)_g->p);
        if(_g->t==2) _clrS((picojs_scope*)_g->p);
    }
    for(int i=0;i<picojs_gn;i++) if(picojs_gr[i])
        for(_g=picojs_gl;_g;_g=_g->n) if(_g->p==picojs_gr[i]){
            if(_g->t==0) _ma((picojs_ast*)picojs_gr[i]);
            else if(_g->t==1) _mo((picojs_obj*)picojs_gr[i]);
            else if(_g->t==2) _ms((picojs_scope*)picojs_gr[i]);
            else if(_g->t==3) _g->m=1;
            break;
        }
    picojs_gc **p=&picojs_gl;
    while(*p) {
        if(!(*p)->m) {
            picojs_gc *x=*p; *p=x->n; int t=x->t;
            if(t==0||t==3) free(x->p);
            else if(t==1) { picojs_obj*o=(picojs_obj*)x->p;
                if(o->ot==0){free(o->ob.k);free(o->ob.v);}
                else if(o->ot==1) free(o->ar.a);
                free(o);
            } else if(t==2) { picojs_scope*s=(picojs_scope*)x->p; free(s->kn); free(s->vl); free(s); }
            free(x);
        } else p=&(*p)->n;
    }
    picojs_gct=0;
}

/* ----- Lexer ----- */
static int _kw(char*s) {
#ifdef __AVR__
    /* PROGMEM: keyword strings live in flash only, saving ~56 bytes RAM */
    if(!strcmp_P(s,PSTR("var")))      return T_VAR;
    if(!strcmp_P(s,PSTR("let")))      return T_LET;
    if(!strcmp_P(s,PSTR("const")))    return T_CONST;
    if(!strcmp_P(s,PSTR("if")))       return T_IF;
    if(!strcmp_P(s,PSTR("else")))     return T_ELSE;
    if(!strcmp_P(s,PSTR("while")))    return T_WHILE;
    if(!strcmp_P(s,PSTR("for")))      return T_FOR;
    if(!strcmp_P(s,PSTR("function")))return T_FUNC;
    if(!strcmp_P(s,PSTR("return")))   return T_RET;
    if(!strcmp_P(s,PSTR("this")))     return T_THIS;
    if(!strcmp_P(s,PSTR("true")))     return T_TRUE;
    if(!strcmp_P(s,PSTR("false")))    return T_FALSE;
    if(!strcmp_P(s,PSTR("null")))     return T_NULL;
    if(!strcmp_P(s,PSTR("undefined")))return T_UND;
#else
    static const struct{const char*k;int v;}t[]={
        {"var",T_VAR},{"let",T_LET},{"const",T_CONST},{"if",T_IF},
        {"else",T_ELSE},{"while",T_WHILE},{"for",T_FOR},{"function",T_FUNC},
        {"return",T_RET},{"this",T_THIS},{"true",T_TRUE},{"false",T_FALSE},
        {"null",T_NULL},{"undefined",T_UND}};
    for(int i=0;i<14;i++) if(!strcmp(s,t[i].k)) return t[i].v;
#endif
    return T_ID;
}

/*
 * _oom: report out-of-memory and abort current execution.
 */
static void _oom(void) { _err(_ERRS("out of memory")); }

static void _nxt(void) {
    while(picojs_src[picojs_pos]&&isspace(picojs_src[picojs_pos])) picojs_pos++;
    if(!picojs_src[picojs_pos]){picojs_tk=T_EOF;return;}
    if(picojs_src[picojs_pos]=='/'&&picojs_src[picojs_pos+1]=='/'){
        while(picojs_src[picojs_pos]&&picojs_src[picojs_pos]!='\n') picojs_pos++;
        _nxt(); return;
    }
    if(picojs_src[picojs_pos]=='/'&&picojs_src[picojs_pos+1]=='*'){
        picojs_pos+=2;
        while(picojs_src[picojs_pos]&&!(picojs_src[picojs_pos]=='*'&&picojs_src[picojs_pos+1]=='/'))
            picojs_pos++;
        picojs_pos+=2; _nxt(); return;
    }
    if(isdigit(picojs_src[picojs_pos])){
        if(picojs_src[picojs_pos]=='0'&&(picojs_src[picojs_pos+1]=='x'||picojs_src[picojs_pos+1]=='X')){
            picojs_pos+=2; picojs_tn=0;
            while(isxdigit(picojs_src[picojs_pos])){
                picojs_tn=picojs_tn*16+(picojs_src[picojs_pos]<='9'?
                    picojs_src[picojs_pos]-'0':tolower(picojs_src[picojs_pos])-'a'+10);
                picojs_pos++;
            }
            picojs_tk=T_NUM; return;
        }
        char *e; picojs_tn=strtod(picojs_src+picojs_pos,&e);
        picojs_pos=(int)(e-picojs_src); picojs_tk=T_NUM; return;
    }
    if(picojs_src[picojs_pos]=='"'||picojs_src[picojs_pos]=='\''){
        char q=picojs_src[picojs_pos++]; int l=0,c=16;
        picojs_ts=_M(char*,c); if(!picojs_ts) _oom();
        _GT(picojs_ts);
        while(picojs_src[picojs_pos]&&picojs_src[picojs_pos]!=q){
            if(picojs_src[picojs_pos]=='\\'){ picojs_pos++;
                if(picojs_src[picojs_pos]=='n') picojs_ts[l++]='\n';
                else if(picojs_src[picojs_pos]=='t') picojs_ts[l++]='\t';
                else picojs_ts[l++]=picojs_src[picojs_pos];
            } else picojs_ts[l++]=picojs_src[picojs_pos];
            picojs_pos++;
            if(l>=c-1){c*=2;picojs_ts=_R(char*,picojs_ts,c);if(!picojs_ts)_oom();}
        }
        picojs_ts[l]=0; picojs_pos++; picojs_tk=T_STR; return;
    }
    if(isalpha(picojs_src[picojs_pos])||picojs_src[picojs_pos]=='_'||picojs_src[picojs_pos]=='$'){
        int st=picojs_pos;
        while(isalnum(picojs_src[picojs_pos])||picojs_src[picojs_pos]=='_'||picojs_src[picojs_pos]=='$')
            picojs_pos++;
        int len=picojs_pos-st;
        picojs_ts=_M(char*,len+1); if(!picojs_ts) _oom();
        memcpy(picojs_ts,picojs_src+st,len);
        picojs_ts[len]=0;
        picojs_tk=_kw(picojs_ts);
        /* Only track identifiers in GC; keywords are freed immediately */
        if(picojs_tk==T_ID) { _GT(picojs_ts); } else { free(picojs_ts); picojs_ts=0; }
        return;
    }
    char c=picojs_src[picojs_pos++];
    if(c=='+'&&picojs_src[picojs_pos]=='+'){picojs_pos++;picojs_tk=T_PP;return;}
    if(c=='-'&&picojs_src[picojs_pos]=='-'){picojs_pos++;picojs_tk=T_MM;return;}
    if(c=='='&&picojs_src[picojs_pos]=='='){picojs_pos++;picojs_tk=T_EQ;return;}
    if(c=='!'&&picojs_src[picojs_pos]=='='){picojs_pos++;picojs_tk=T_NE;return;}
    if(c=='<'&&picojs_src[picojs_pos]=='='){picojs_pos++;picojs_tk=T_LE;return;}
    if(c=='>'&&picojs_src[picojs_pos]=='='){picojs_pos++;picojs_tk=T_GE;return;}
    if(c=='<'&&picojs_src[picojs_pos]=='<'){picojs_pos++;picojs_tk=T_SHL;return;}
    if(c=='>'&&picojs_src[picojs_pos]=='>'&&picojs_src[picojs_pos+1]=='>'){picojs_pos+=2;picojs_tk=T_USHR;return;}
    if(c=='>'&&picojs_src[picojs_pos]=='>'){picojs_pos++;picojs_tk=T_SHR;return;}
    if(c=='&'&&picojs_src[picojs_pos]=='&'){picojs_pos++;picojs_tk=T_AND;return;}
    if(c=='&'){picojs_tk=T_BAND;return;}
    if(c=='|'&&picojs_src[picojs_pos]=='|'){picojs_pos++;picojs_tk=T_OR;return;}
    if(c=='|'){picojs_tk=T_BOR;return;}
    if(c=='^'){picojs_tk=T_XOR;return;}
    picojs_tk=c;
}

static void _mt(int t){if(picojs_tk!=t)_err(_ERRS("unexpected token")); _nxt();}

/* ----- Parser: common helpers ----- */
static picojs_ast *_expr(int);
static picojs_ast *_stmt(void);

/* parse comma-separated expr list (call args, array elements) */
static picojs_ast** _pal(int end,int *np){
    *np=0;
    if(picojs_tk==end){_mt(end); return 0;}
    int c=4; picojs_ast**a=_M(picojs_ast**,c*sizeof(picojs_ast*));
    if(!a) _oom();
    a[(*np)++]=_expr(0);
    while(picojs_tk==','){_nxt();if(*np>=c){c*=2;a=_R(picojs_ast**,a,c*sizeof(picojs_ast*));}
    a[(*np)++]=_expr(0);}
    _mt(end); return a;
}

/* parse function parameter list */
static char** _pp(int *np){
    _mt('('); int c=4; char**p=_M(char**,c*sizeof(char*)); if(!p)_oom(); *np=0;
    if(picojs_tk!=')'){p[*np]=picojs_ts;picojs_ts=0;_nxt();(*np)++;
        while(picojs_tk==','){_nxt();if(*np>=c){c*=2;p=_R(char**,p,c*sizeof(char*));}
        p[*np]=picojs_ts;picojs_ts=0;_nxt();(*np)++;}}
    _mt(')'); return p;
}

/* parse block body { stmts } */
static picojs_ast *_pb(void){
    _mt('{'); picojs_ast*b=_NEW(picojs_ast);if(!b)_oom();_GA(b);b->t=N_BLK;
    int c=4; b->blk.s=_M(picojs_ast**,c*sizeof(picojs_ast*)); if(!b->blk.s)_oom(); b->blk.ns=0;
    while(picojs_tk!='}'){if(b->blk.ns>=c){c*=2;b->blk.s=_R(picojs_ast**,b->blk.s,c*sizeof(picojs_ast*));}
    b->blk.s[b->blk.ns++]=_stmt();}
    _mt('}'); return b;
}

/* parse var/let/const declaration(s), returns N_BLK of N_VAR nodes */
static picojs_ast *_pvar(int k){
    picojs_ast*blk=_NEW(picojs_ast);if(!blk)_oom();_GA(blk);blk->t=N_BLK;
    int c=4; blk->blk.s=_M(picojs_ast**,c*sizeof(picojs_ast*)); if(!blk->blk.s)_oom(); blk->blk.ns=0;
    do{char*nm=picojs_ts; picojs_ts=0; _mt(T_ID);
        picojs_ast*ini=0;if(picojs_tk=='='){_nxt();ini=_expr(0);}
        picojs_ast*d=_NEW(picojs_ast);if(!d)_oom();_GA(d);d->t=N_VAR;d->vr.n=nm;d->vr.i=ini;d->vr.k=k;
        if(blk->blk.ns>=c){c*=2;blk->blk.s=_R(picojs_ast**,blk->blk.s,c*sizeof(picojs_ast*));}
        blk->blk.s[blk->blk.ns++]=d;
    }while(picojs_tk==','&&(_nxt(),1));
    return blk;
}

/* ----- Parser ----- */
static picojs_ast *_prim(void) {
    if(picojs_tk==T_NUM){picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_NUM;n->n=picojs_tn;_nxt();return n;}
    if(picojs_tk==T_STR){picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_STR;n->s=picojs_ts;picojs_ts=0;_nxt();return n;}
    if(picojs_tk==T_ID){picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_ID;n->s=picojs_ts;picojs_ts=0;_nxt();return n;}
    if(picojs_tk==T_TRUE||picojs_tk==T_FALSE){picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_BOOL;
        n->n=picojs_tk==T_TRUE;_nxt();return n;}
    if(picojs_tk==T_NULL){picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_NULL;_nxt();return n;}
    if(picojs_tk==T_UND){picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_UND;_nxt();return n;}
    if(picojs_tk==T_THIS){picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_THIS;_nxt();return n;}
    if(picojs_tk=='('){_nxt();picojs_ast*e=_expr(0);_mt(')');return e;}
    if(picojs_tk=='['){
        _nxt(); picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_ARR;
        n->ar.a=_pal(']',&n->ar.n); return n;
    }
    if(picojs_tk=='{'){
        _nxt(); picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_OBJ;
        int c=4; n->ob.k=_M(char**,c*sizeof(char*)); if(!n->ob.k)_oom();
        n->ob.v=_M(picojs_ast**,c*sizeof(picojs_ast*)); if(!n->ob.v)_oom(); n->ob.n=0;
        if(picojs_tk!='}'){
            char*ky=picojs_ts; picojs_ts=0; _nxt(); _mt(':');
            if(n->ob.n>=c){c*=2;n->ob.k=_R(char**,n->ob.k,c*sizeof(char*));n->ob.v=_R(picojs_ast**,n->ob.v,c*sizeof(picojs_ast*));}
            n->ob.k[n->ob.n]=ky; n->ob.v[n->ob.n++]=_expr(0);
            while(picojs_tk==','){_nxt();
                ky=picojs_ts; picojs_ts=0; _nxt(); _mt(':');
                if(n->ob.n>=c){c*=2;n->ob.k=_R(char**,n->ob.k,c*sizeof(char*));n->ob.v=_R(picojs_ast**,n->ob.v,c*sizeof(picojs_ast*));}
                n->ob.k[n->ob.n]=ky; n->ob.v[n->ob.n++]=_expr(0);}
        }
        _mt('}'); return n;
    }
    if(picojs_tk==T_FUNC){
        _nxt(); picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_FN;
        if(picojs_tk==T_ID) _nxt();
        n->fn.p=_pp(&n->fn.np);
        n->fn.b=_pb();
        return n;
    }
    _err(_ERRS("bad token"));
}

static picojs_ast *_post(picojs_ast*l){
    for(;;){
        if(picojs_tk=='.'){_nxt();picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_MEM;
            n->mem.o=l; n->mem.m=picojs_ts; picojs_ts=0; _mt(T_ID); l=n;}
        else if(picojs_tk=='['){_nxt();picojs_ast*i=_expr(0);_mt(']');
            picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_IDX;n->idx.o=l;n->idx.i=i;l=n;}
        else if(picojs_tk=='('){_nxt();picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_CALL;
            n->call.f=l; n->call.a=_pal(')',&n->call.na); l=n;}
        else if(picojs_tk==T_PP||picojs_tk==T_MM){
            int op=picojs_tk;_nxt();
            picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_PFX;n->un.op=op;n->un.a=l;l=n;}
        else break;
    }
    return l;
}

static int _pr(int op){
    if(op==T_OR)return 3;if(op==T_AND)return 4;
    if(op==T_BOR)return 5;if(op==T_XOR)return 6;if(op==T_BAND)return 7;
    if(op==T_EQ||op==T_NE)return 8;
    if(op=='<'||op=='>'||op==T_LE||op==T_GE)return 9;
    if(op==T_SHL||op==T_SHR||op==T_USHR)return 10;
    if(op=='+'||op=='-')return 11;if(op=='*'||op=='/'||op=='%')return 12;
    return -1;
}

static picojs_ast *_expr(int p){
    picojs_ast*l;
    if(picojs_tk=='!'||picojs_tk=='-'||picojs_tk=='+'||picojs_tk=='~'){
        int op=picojs_tk; _nxt(); picojs_ast*a=_expr(15);
        picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_UN;n->un.op=op;n->un.a=a; l=n;
    } else l=_prim();
    l=_post(l);
    while(picojs_tk!=')'&&picojs_tk!=']'&&picojs_tk!='}'&&picojs_tk!=','
          &&picojs_tk!=';'&&picojs_tk!=T_EOF&&picojs_tk!=':'&&picojs_tk!='?'
          &&picojs_tk!='='&&_pr(picojs_tk)>=p){
        int op=picojs_tk; _nxt(); picojs_ast*r=_expr(_pr(op)+1);
        picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_BIN;n->bin.op=op;n->bin.l=l;n->bin.r=r; l=n;
    }
    if(picojs_tk=='?'){_nxt();picojs_ast*t=_expr(0);_mt(':');picojs_ast*e=_expr(2);
        picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_IF;n->iff.c=l;n->iff.t=t;n->iff.e=e; l=n;}
    if(picojs_tk=='='){_nxt();picojs_ast*r=_expr(1);
        picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_ASS;n->ass.l=l;n->ass.r=r; l=n;}
    return l;
}

static picojs_ast *_stmt(void) {
    if(picojs_tk==T_IF){
        _nxt();_mt('(');picojs_ast*c=_expr(0);_mt(')');
        picojs_ast*t=_stmt(),*e=0;
        if(picojs_tk==T_ELSE){_nxt();e=_stmt();}
        picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_IF;n->iff.c=c;n->iff.t=t;n->iff.e=e; return n;
    }
    if(picojs_tk==T_WHILE){
        _nxt();_mt('(');picojs_ast*c=_expr(0);_mt(')');picojs_ast*b=_stmt();
        picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_WH;n->wh.c=c;n->wh.b=b; return n;
    }
    if(picojs_tk==T_FOR){
        _nxt();_mt('(');picojs_ast*i=0,*c=0,*s=0;
        if(picojs_tk!=';'){
            if(picojs_tk==T_VAR||picojs_tk==T_LET||picojs_tk==T_CONST){
                int k=picojs_tk==T_LET?1:picojs_tk==T_CONST?2:0; _nxt();
                i=_pvar(k);
            } else i=_expr(0);
        }
        _mt(';'); if(picojs_tk!=';') c=_expr(0); _mt(';');
        if(picojs_tk!=')') s=_expr(0); _mt(')'); picojs_ast*b=_stmt();
        picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_FOR;n->fr.i=i;n->fr.c=c;n->fr.s=s;n->fr.b=b; return n;
    }
    if(picojs_tk==T_RET){
        _nxt();picojs_ast*v=0;if(picojs_tk!=';')v=_expr(0);
        if(picojs_tk==';')_nxt();
        picojs_ast*n=_NEW(picojs_ast);if(!n)_oom();_GA(n);n->t=N_RET;n->ret.v=v; return n;
    }
    if(picojs_tk==T_VAR||picojs_tk==T_LET||picojs_tk==T_CONST){
        int k=picojs_tk==T_LET?1:picojs_tk==T_CONST?2:0; _nxt();
        picojs_ast*blk=_pvar(k); if(picojs_tk==';')_nxt(); return blk;
    }
    if(picojs_tk==T_FUNC){
        _nxt(); char*nm=picojs_ts; picojs_ts=0; _mt(T_ID);
        picojs_ast*f=_NEW(picojs_ast);if(!f)_oom();_GA(f);f->t=N_FN;
        f->fn.p=_pp(&f->fn.np);
        f->fn.b=_pb();
        picojs_ast*d=_NEW(picojs_ast);if(!d)_oom();_GA(d);d->t=N_VAR;d->vr.n=nm;d->vr.i=f;d->vr.k=0;
        return d;
    }
    if(picojs_tk==';'){_nxt();return 0;}
    if(picojs_tk=='{') return _pb();
    picojs_ast*e=_expr(0); if(picojs_tk==';')_nxt(); return e;
}

/* ----- Runtime ----- */
static picojs_val _vnum(double d){picojs_val v;v.t=PICOJS_NUM;v.n=d;v.ret=0;return v;}
static picojs_val _vbol(int b){picojs_val v;v.t=PICOJS_BOOL;v.n=(double)b;v.ret=0;return v;}
static picojs_val _vstr(char*s){picojs_val v;v.t=PICOJS_STR;v.s=s;v.ret=0;return v;}
static picojs_val _vobj(picojs_obj*o){picojs_val v;v.t=PICOJS_OBJ;v.o=o;v.ret=0;return v;}
static double _toN(picojs_val v){return v.t<=PICOJS_BOOL?v.n:v.t==PICOJS_STR?atof(v.s):0;}

/*
 * _toS: convert value to string representation.
 * On AVR (Arduino Uno), sprintf("%.15g",...) pulls in the full
 * floating-point printf library (~1.5 KB flash).  We use dtostrf/ltoa
 * instead, which uses zero extra flash.
 */
static const char *_toS(picojs_val v){
    /* Reusable buffer — used for numbers on all platforms,
     * and for type-name literals on AVR (PROGMEM → RAM copy) */
    static char b[24];
    if(v.t==PICOJS_STR) return v.s;
    if(v.t==PICOJS_NUM||v.t==PICOJS_BOOL){
#ifdef __AVR__
        long iv = (long)v.n;
        if(v.n == (double)iv && v.n >= -2147483648.0 && v.n <= 2147483647.0) {
            ltoa(iv, b, 10);
        } else {
            dtostrf(v.n, 0, 6, b);
            char *dot = strchr(b, '.');
            if(dot) {
                char *p = b + strlen(b) - 1;
                while(p > dot && *p == '0') { *p = '\0'; p--; }
                if(p == dot) *p = '\0';
            }
        }
#else
        sprintf(b, "%.15g", v.n);
#endif
        return b;
    }
    /* On AVR: copy type-name strings from PROGMEM to static buffer */
    /* Saves ~21 bytes of RAM ("null" + "undefined" + "[obj]") */
    if(v.t==PICOJS_NULL){
#ifdef __AVR__
        strcpy_P(b, PSTR("null")); return b;
#else
        return "null";
#endif
    }
    if(v.t==PICOJS_UNDEF){
#ifdef __AVR__
        strcpy_P(b, PSTR("undefined")); return b;
#else
        return "undefined";
#endif
    }
    /* object or unknown type */
#ifdef __AVR__
    strcpy_P(b, PSTR("[obj]")); return b;
#else
    return "[obj]";
#endif
}

static picojs_val *_sg(picojs_scope*sc,const char*nm){
    for(;sc;sc=sc->up) for(int i=0;i<sc->n;i++) if(!strcmp(sc->kn[i],nm)) return &sc->vl[i];
    return 0;
}
static void _sd(picojs_scope*sc,const char*nm,picojs_val v){
    for(picojs_scope*s=sc;s;s=s->up) for(int i=0;i<s->n;i++)
        if(!strcmp(s->kn[i],nm)){s->vl[i]=v;return;}
    int n=sc->n++; 
    /* First allocation: reserve 8 slots to avoid per-register realloc fragmentation */
    if(!sc->kn){
        sc->kn=_M(char**,8*sizeof(char*)); if(!sc->kn) _oom();
        sc->vl=_M(picojs_val*,8*sizeof(picojs_val)); if(!sc->vl) _oom();
    } else {
        sc->kn=_R(char**,sc->kn,sizeof(char*)*sc->n); if(!sc->kn) _oom();
        sc->vl=_R(picojs_val*,sc->vl,sizeof(picojs_val)*sc->n); if(!sc->vl) _oom();
    }
    sc->kn[n]=nm; sc->vl[n]=v;
}

static picojs_obj *_mkobj(int ot,picojs_obj*pr){
    picojs_obj*o=_NEW(picojs_obj);if(!o)_oom();_GO(o);o->ot=ot;o->pr=pr;return o;
}

static picojs_val _oget(picojs_obj*o,char*nm){
    for(;o;o=o->pr){
        if(o->ot==0){for(int i=0;i<o->ob.n;i++) if(!strcmp(o->ob.k[i],nm)) return o->ob.v[i];}
        else if(o->ot==1){if(!strcmp(nm,"length")) return _vnum(o->ar.l);}
    }
    return picojs_UND;
}

static void _oset(picojs_obj*o,char*nm,picojs_val v){
    if(!o||o->ot!=0) return;
    for(int i=0;i<o->ob.n;i++) if(!strcmp(o->ob.k[i],nm)){o->ob.v[i]=v;return;}
    int n=o->ob.n++;
    {void*_t=_R(char**,o->ob.k,sizeof(char*)*o->ob.n);if(!_t)_oom();o->ob.k=_t;}
    {void*_t=_R(picojs_val*,o->ob.v,sizeof(picojs_val)*o->ob.n);if(!_t)_oom();o->ob.v=_t;}
    o->ob.k[n]=nm; o->ob.v[n]=v;
}

static picojs_val _ev(picojs_ast*,picojs_scope*,picojs_val);

/* common assignment helper (used by N_ASS and N_PFX) */
static void _set(picojs_ast*l,picojs_scope*sc,picojs_val th,picojs_val v){
    v.ret=0;
    if(l->t==N_ID){picojs_val*p=_sg(sc,l->s);if(p)*p=v;else _sd(sc,l->s,v);}
    else if(l->t==N_MEM){picojs_val o=_ev(l->mem.o,sc,th);
        if(o.t==PICOJS_OBJ)_oset(o.o,l->mem.m,v);}
    else if(l->t==N_IDX){picojs_val o=_ev(l->idx.o,sc,th),i=_ev(l->idx.i,sc,th);
        if(o.t==PICOJS_OBJ&&o.o->ot==1&&i.t==PICOJS_NUM){
            int x=(int)i.n;if(x>=0&&x<o.o->ar.l)o.o->ar.a[x]=v;}
        else if(o.t==PICOJS_OBJ)_oset(o.o,(char*)_toS(i),v);}
}

static picojs_val _call(picojs_obj*fn,picojs_val*av,int ac,picojs_val th){
    if(fn->ot!=2) _err(_ERRS("not a function"));
    if(fn->f.nat) return fn->f.fn(ac,av);
    picojs_scope*ns=_NEW(picojs_scope);if(!ns)_oom();_GS(ns);ns->up=fn->f.e;ns->n=0;
    /* Pre-allocate for all params + "this" to avoid per-param realloc */
    int cap=fn->f.np+1;
    ns->kn=_M(char**,cap*sizeof(char*));if(!ns->kn)_oom();
    ns->vl=_M(picojs_val*,cap*sizeof(picojs_val));if(!ns->vl)_oom();
    for(int i=0;i<fn->f.np&&i<ac;i++){
        ns->kn[ns->n]=fn->f.p[i]; ns->vl[ns->n]=av[i]; ns->n++;
    }
    ns->kn[ns->n]=(char*)"this"; ns->vl[ns->n]=th; ns->n++;
    picojs_val rt=picojs_UND;
    for(int i=0;i<fn->f.b->blk.ns;i++){
        picojs_val r=_ev(fn->f.b->blk.s[i],ns,th);
        if(r.ret) return r; rt=r;
    }
    return rt;
}

static picojs_val _ev(picojs_ast*n,picojs_scope*sc,picojs_val th){
    if(!n) return picojs_UND;
    switch(n->t){
    case N_NUM: return _vnum(n->n);
    case N_BOOL: return _vbol(n->n);
    case N_STR: return _vstr(n->s);
    case N_NULL: return picojs_NUL;
    case N_UND: return picojs_UND;
    case N_ID:{picojs_val*v=_sg(sc,n->s);return v?*v:picojs_UND;}
    case N_BIN:{
        picojs_val l=_ev(n->bin.l,sc,th),r=_ev(n->bin.r,sc,th);
        if(n->bin.op=='+'&&(l.t==PICOJS_STR||r.t==PICOJS_STR)){
            const char*a=_toS(l),*b=_toS(r);
            char*s=_M(char*,strlen(a)+strlen(b)+1);if(!s)_oom();_GT(s);
            strcpy(s,a);strcat(s,b);return _vstr(s);
        }
        double x=_toN(l),y=_toN(r);
        switch(n->bin.op){
        case '+':return _vnum(x+y);case '-':return _vnum(x-y);case '*':return _vnum(x*y);
        case '/':return _vnum(y?x/y:0);case '%':return _vnum(fmod(x,y));
        case T_EQ:return _vnum((l.t==r.t)?(l.t==PICOJS_STR?!strcmp(l.s,r.s):x==y):0);
        case T_NE:return _vnum((l.t!=r.t)||(l.t==PICOJS_STR?!!strcmp(l.s,r.s):x!=y));
        case '<':return _vnum(x<y);case '>':return _vnum(x>y);
        case T_LE:return _vnum(x<=y);case T_GE:return _vnum(x>=y);
        case T_AND:return _vnum(_toN(l)&&_toN(r));case T_OR:return _vnum(_toN(l)||_toN(r));
        case T_BAND:return _vnum((int)_toN(l)&(int)_toN(r));
        case T_BOR:return _vnum((int)_toN(l)|(int)_toN(r));
        case T_XOR:return _vnum((int)_toN(l)^(int)_toN(r));
        case T_SHL:return _vnum((int)_toN(l)<<(int)_toN(r));
        case T_SHR:return _vnum((int)_toN(l)>>(int)_toN(r));
        case T_USHR:return _vnum((int)((unsigned int)(int)_toN(l)>>(int)_toN(r)));
        }return picojs_UND;
    }
    case N_UN:{
        picojs_val a=_ev(n->un.a,sc,th);
        if(n->un.op=='-') return _vnum(-_toN(a));
        if(n->un.op=='~') return _vnum(~(int)_toN(a));
        if(n->un.op=='!') return _vbol(!_toN(a));
        return a;
    }
    case N_ASS:{picojs_val r=_ev(n->ass.r,sc,th);_set(n->ass.l,sc,th,r);return r;}
    case N_PFX:{  /* postfix ++ / -- : returns OLD value */
        picojs_val old=_ev(n->un.a,sc,th);
        _set(n->un.a,sc,th,_vnum(_toN(old)+(n->un.op==T_PP?1:-1)));
        return old;
    }
    case N_IF: return _toN(_ev(n->iff.c,sc,th))?_ev(n->iff.t,sc,th):(n->iff.e?_ev(n->iff.e,sc,th):picojs_UND);
    case N_WH:{picojs_val r=picojs_UND;while(_toN(_ev(n->wh.c,sc,th))) r=_ev(n->wh.b,sc,th);return r;}
    case N_FOR:{picojs_val r=picojs_UND;if(n->fr.i) _ev(n->fr.i,sc,th);
        while(!n->fr.c||_toN(_ev(n->fr.c,sc,th))){r=_ev(n->fr.b,sc,th);
        if(n->fr.s) _ev(n->fr.s,sc,th);if(r.ret)break;}return r;}
    case N_FN:{picojs_obj*f=_mkobj(2,0);f->f.p=n->fn.p;f->f.np=n->fn.np;
        f->f.b=n->fn.b;f->f.e=sc;return _vobj(f);}
    case N_CALL:{
        picojs_val fv=_ev(n->call.f,sc,th);
        picojs_val*av=0; picojs_val th2=th;
        if(n->call.f->t==N_MEM) th2=_ev(n->call.f->mem.o,sc,th);
        if(n->call.na>0){
            av=_M(picojs_val*,n->call.na*sizeof(picojs_val));if(!av)_oom();
            for(int i=0;i<n->call.na;i++) av[i]=_ev(n->call.a[i],sc,th);
        }
        if(fv.t!=PICOJS_OBJ||fv.o->ot!=2){if(av)free(av);_err(_ERRS("not callable"));}
        picojs_val res=_call(fv.o,av,n->call.na,th2); if(av)free(av); return res;
    }
    case N_RET:{picojs_val v=n->ret.v?_ev(n->ret.v,sc,th):picojs_UND;v.ret=1;return v;}
    case N_BLK:{picojs_val r=picojs_UND;for(int i=0;i<n->blk.ns;i++){r=_ev(n->blk.s[i],sc,th);if(r.ret)return r;}return r;}
    case N_VAR:{picojs_val i=n->vr.i?_ev(n->vr.i,sc,th):picojs_UND;_sd(sc,n->vr.n,i);return i;}
    case N_MEM:{picojs_val o=_ev(n->mem.o,sc,th);return o.t==PICOJS_OBJ?_oget(o.o,n->mem.m):picojs_UND;}
    case N_IDX:{picojs_val o=_ev(n->idx.o,sc,th),i=_ev(n->idx.i,sc,th);
        if(o.t==PICOJS_OBJ&&o.o->ot==1&&i.t==PICOJS_NUM){int x=(int)i.n;
        return(x>=0&&x<o.o->ar.l)?o.o->ar.a[x]:picojs_UND;}
        return o.t==PICOJS_OBJ?_oget(o.o,(char*)_toS(i)):picojs_UND;}
    case N_OBJ:{picojs_obj*o=_mkobj(0,0);for(int i=0;i<n->ob.n;i++) _oset(o,n->ob.k[i],_ev(n->ob.v[i],sc,th));return _vobj(o);}
    case N_ARR:{picojs_obj*a=_mkobj(1,0);a->ar.a=_M(picojs_val*,n->ar.n*sizeof(picojs_val));
        if(!a->ar.a)_oom();
        a->ar.l=n->ar.n;for(int i=0;i<n->ar.n;i++) a->ar.a[i]=_ev(n->ar.a[i],sc,th);return _vobj(a);}
    case N_THIS: return th;
    }
    return picojs_UND;
}

/* ===== Public functions ===== */

void picojs_init(void) {
    picojs_UND.t=PICOJS_UNDEF; picojs_UND.ret=0;
    picojs_NUL.t=PICOJS_NULL; picojs_NUL.ret=0;
    picojs_src = 0; picojs_pos = 0; picojs_tk = 0;
    picojs_ts = 0; picojs_tn = 0;
    picojs_err_buf[0] = '\0';
    picojs_last_val = picojs_UND;
    picojs_gl = 0; picojs_gn = 0; picojs_gct = 0;
    picojs_glb = _NEW(picojs_scope); _GS(picojs_glb); _GR(picojs_glb);
}

int picojs_exec(const char *code) {
    picojs_src = (char*)code; picojs_pos = 0;
    _nxt();
    picojs_last_val = picojs_UND;
    while(picojs_tk != T_EOF) {
        picojs_ast *s = _stmt();
        picojs_last_val = _ev(s, picojs_glb, picojs_UND);
    }
    return 0;
}

int picojs_exec_safe(const char *code) {
    picojs_err_buf[0] = '\0';
    picojs_use_jb = 1;
    if (setjmp(picojs_jb) != 0) {
        picojs_use_jb = 0;
        picojs_last_val = picojs_UND;
        return -1;
    }
    int result = picojs_exec(code);
    picojs_use_jb = 0;
    return result;
}

const char *picojs_last_error(void) {
    return picojs_err_buf;
}

picojs_val picojs_last_result(void) {
    return picojs_last_val;
}

void picojs_register(const char *name, picojs_native_fn fn) {
    picojs_obj *f = _mkobj(2, 0); f->f.nat = 1; f->f.fn = fn;
    _sd(picojs_glb, (char*)name, _vobj(f));
}

void picojs_cleanup(void) { _gc(); }

/* ===== Value helper functions for native extensions ===== */

picojs_val picojs_num(double d) { return _vnum(d); }
picojs_val picojs_str(const char *s) { char *c = _DUP(s); if(!c) _oom(); _GT(c); return _vstr(c); }
picojs_val picojs_bool(int b) { return _vbol(b); }
picojs_val picojs_null(void) { return picojs_NUL; }
picojs_val picojs_undef(void) { return picojs_UND; }

int picojs_is_num(picojs_val v)   { return v.t == PICOJS_NUM; }
int picojs_is_str(picojs_val v)   { return v.t == PICOJS_STR; }
int picojs_is_bool(picojs_val v)  { return v.t == PICOJS_BOOL; }
int picojs_is_obj(picojs_val v)   { return v.t == PICOJS_OBJ; }
int picojs_is_null(picojs_val v)  { return v.t == PICOJS_NULL; }
int picojs_is_undef(picojs_val v) { return v.t == PICOJS_UNDEF; }

double picojs_to_num(picojs_val v) { return _toN(v); }
const char *picojs_to_str(picojs_val v) { return _toS(v); }

#endif /* PICOJS_IMPLEMENTATION */
#endif /* PICOJS_H */