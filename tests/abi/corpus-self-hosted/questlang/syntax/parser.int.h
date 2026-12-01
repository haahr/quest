#ifndef QUEST_INTF_QUESTLANG__SYNTAX__PARSER_H
#define QUEST_INTF_QUESTLANG__SYNTAX__PARSER_H
#include "quest_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "questlang/common/location.int.h"
#include "questlang/common/diagbag.int.h"
#include "questlang/syntax/tokens.int.h"
#include "questlang/syntax/ast.int.h"
#include "collections/vector.int.h"
#ifndef QUEST_TYPE_QTuple_String_Int_Int_TYPEDEF
#define QUEST_TYPE_QTuple_String_Int_Int_TYPEDEF
typedef struct QTuple_String_Int_Int QTuple_String_Int_Int;
#endif
#ifndef QUEST_TYPE_QTuple_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_QVal_TYPEDEF
typedef struct QTuple_QVal QTuple_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end_TYPEDEF
typedef struct QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end;
#endif
#ifndef QUEST_TYPE_QOption_assign_at_bang_c_9d67c602c649263b_TYPEDEF
#define QUEST_TYPE_QOption_assign_at_bang_c_9d67c602c649263b_TYPEDEF
typedef struct QOption_assign_at_bang_c_9d67c602c649263b QOption_assign_at_bang_c_9d67c602c649263b;
#endif
#ifndef QUEST_TYPE_QTuple_Char_TYPEDEF
#define QUEST_TYPE_QTuple_Char_TYPEDEF
typedef struct QTuple_Char QTuple_Char;
#endif
#ifndef QUEST_TYPE_QTuple_Int_TYPEDEF
#define QUEST_TYPE_QTuple_Int_TYPEDEF
typedef struct QTuple_Int QTuple_Int;
#endif
#ifndef QUEST_TYPE_QTuple_Real_TYPEDEF
#define QUEST_TYPE_QTuple_Real_TYPEDEF
typedef struct QTuple_Real QTuple_Real;
#endif
#ifndef QUEST_TYPE_QTuple_String_TYPEDEF
#define QUEST_TYPE_QTuple_String_TYPEDEF
typedef struct QTuple_String QTuple_String;
#endif
#ifndef QUEST_TYPE_QOption_charVal_QTuple_C_858f5528ce3cda86_TYPEDEF
#define QUEST_TYPE_QOption_charVal_QTuple_C_858f5528ce3cda86_TYPEDEF
typedef struct QOption_charVal_QTuple_C_858f5528ce3cda86 QOption_charVal_QTuple_C_858f5528ce3cda86;
#endif
#ifndef QUEST_TYPE_QTuple_QOption_assign_at_723595ebb1959a6e_TYPEDEF
#define QUEST_TYPE_QTuple_QOption_assign_at_723595ebb1959a6e_TYPEDEF
typedef struct QTuple_QOption_assign_at_723595ebb1959a6e QTuple_QOption_assign_at_723595ebb1959a6e;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QVal_TYPEDEF
typedef struct QTuple_QTuple_String_Int_Int_end_QVal QTuple_QTuple_String_Int_Int_end_QVal;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_9d01f59cb270e31c RecGroup0_0_QTuple_Strin_9d01f59cb270e31c;
#endif
#ifndef QUEST_TYPE_QTuple_String_String_TYPEDEF
#define QUEST_TYPE_QTuple_String_String_TYPEDEF
typedef struct QTuple_String_String QTuple_String_String;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_d76052ac4845c382_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_d76052ac4845c382_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_d76052ac4845c382 RecGroup0_0_QTuple_Self1_d76052ac4845c382;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__6296130457467eeb_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__6296130457467eeb_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__6296130457467eeb RecGroup0_0_QTuple_QVal__6296130457467eeb;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_677fd9955907c104_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_677fd9955907c104_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_677fd9955907c104 RecGroup0_0_QTuple_Self1_677fd9955907c104;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_9fa51444ab435999_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_9fa51444ab435999_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_9fa51444ab435999 RecGroup0_0_QTuple_Self1_9fa51444ab435999;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__49536c8a5b3334ae_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__49536c8a5b3334ae_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__49536c8a5b3334ae RecGroup0_0_QTuple_QVal__49536c8a5b3334ae;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7 RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917 RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__512028a68c9e3086_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__512028a68c9e3086_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__512028a68c9e3086 RecGroup0_0_QTuple_QVal__512028a68c9e3086;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1 RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__071ada0d0f71da3b_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__071ada0d0f71da3b_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__071ada0d0f71da3b RecGroup0_0_QTuple_QVal__071ada0d0f71da3b;
#endif
#ifndef QUEST_TYPE_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_TYPEDEF
#define QUEST_TYPE_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_TYPEDEF
typedef struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4 Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4;
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_TYPEDEF
#define QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_TYPEDEF
typedef struct Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280;
#endif
#ifndef QUEST_TYPE_QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_TYPEDEF
#define QUEST_TYPE_QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_TYPEDEF
typedef struct QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_d1191cfcc526293b_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_d1191cfcc526293b_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_d1191cfcc526293b RecGroup0_0_QTuple_Self1_d1191cfcc526293b;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_QVal_end_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_QVal_end_TYPEDEF
typedef struct QTuple_QTuple_QVal_end QTuple_QTuple_QVal_end;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__2d869a01dca091c3_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__2d869a01dca091c3_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__2d869a01dca091c3 RecGroup0_0_QTuple_QVal__2d869a01dca091c3;
#endif
#ifndef QUEST_TYPE_QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3_TYPEDEF
#define QUEST_TYPE_QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3_TYPEDEF
typedef struct QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3 QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_8a5c74d05406195a_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_8a5c74d05406195a_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_8a5c74d05406195a RecGroup0_0_QTuple_Self1_8a5c74d05406195a;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__d48a230e291ac236_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__d48a230e291ac236_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__d48a230e291ac236 RecGroup0_0_QTuple_QVal__d48a230e291ac236;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_853cee0c344c1d26_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_853cee0c344c1d26_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_853cee0c344c1d26 RecGroup0_0_QTuple_Self1_853cee0c344c1d26;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e_TYPEDEF
typedef struct RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e;
#endif
#ifndef QUEST_TYPE_QTuple_Bool_TYPEDEF
#define QUEST_TYPE_QTuple_Bool_TYPEDEF
typedef struct QTuple_Bool QTuple_Bool;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_acc289753a09619d_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_acc289753a09619d_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_acc289753a09619d RecGroup0_0_QTuple_Self1_acc289753a09619d;
#endif
#ifndef QUEST_TYPE_QTuple_Char_String_TYPEDEF
#define QUEST_TYPE_QTuple_Char_String_TYPEDEF
typedef struct QTuple_Char_String QTuple_Char_String;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148 RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148;
#endif
#ifndef QUEST_TYPE_QTuple_String_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_String_QVal_TYPEDEF
typedef struct QTuple_String_QVal QTuple_String_QVal;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1f46030b08063a3b_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1f46030b08063a3b_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_1f46030b08063a3b RecGroup0_0_QTuple_Self1_1f46030b08063a3b;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d;
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_TYPEDEF
#define QUEST_TYPE_QTuple_Int_String_TYPEDEF
typedef struct QTuple_Int_String QTuple_Int_String;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_413313c0449e9fe5_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_413313c0449e9fe5_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_413313c0449e9fe5 RecGroup0_0_QTuple_Self1_413313c0449e9fe5;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__ad8557cddf17a48a_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__ad8557cddf17a48a_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__ad8557cddf17a48a RecGroup0_0_QTuple_QVal__ad8557cddf17a48a;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_6246b784daeb3c0b_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_6246b784daeb3c0b_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_6246b784daeb3c0b RecGroup0_0_QTuple_Self1_6246b784daeb3c0b;
#endif
#ifndef QUEST_TYPE_QTuple_Real_String_TYPEDEF
#define QUEST_TYPE_QTuple_Real_String_TYPEDEF
typedef struct QTuple_Real_String QTuple_Real_String;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__9a786fa8f6027db2_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__9a786fa8f6027db2_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__9a786fa8f6027db2 RecGroup0_0_QTuple_QVal__9a786fa8f6027db2;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_95c9747fe52645e5_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_95c9747fe52645e5_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_95c9747fe52645e5 RecGroup0_0_QTuple_Self1_95c9747fe52645e5;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_c62e042280c20d5a_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_c62e042280c20d5a_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_c62e042280c20d5a RecGroup0_0_QTuple_Self1_c62e042280c20d5a;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__42d4444a96da9a54_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__42d4444a96da9a54_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__42d4444a96da9a54 RecGroup0_0_QTuple_QVal__42d4444a96da9a54;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1e8ce851703cfee4_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1e8ce851703cfee4_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_1e8ce851703cfee4 RecGroup0_0_QTuple_Self1_1e8ce851703cfee4;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43 RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_5baaab61018a4495_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_5baaab61018a4495_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_5baaab61018a4495 RecGroup0_0_QTuple_Self1_5baaab61018a4495;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_cb7901211af9ed1d_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_cb7901211af9ed1d_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_cb7901211af9ed1d RecGroup0_0_QTuple_Self1_cb7901211af9ed1d;
#endif
#ifndef QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_TYPEDEF
#define QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_TYPEDEF
typedef struct QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end;
#endif
#ifndef QUEST_TYPE_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_TYPEDEF
#define QUEST_TYPE_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_TYPEDEF
typedef struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a Rec0_QOption_declDefKind_QTup_631f86f008a9003a;
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_TYPEDEF
#define QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_TYPEDEF
typedef struct Rec0_QTuple_QTuple_String_Int_dd06083f992c650d Rec0_QTuple_QTuple_String_Int_dd06083f992c650d;
#endif
#ifndef QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end_TYPEDEF
#define QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end_TYPEDEF
typedef struct QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end;
#endif
#ifndef QUEST_TYPE_QTuple_String_QVal_QVal_Bool_TYPEDEF
#define QUEST_TYPE_QTuple_String_QVal_QVal_Bool_TYPEDEF
typedef struct QTuple_String_QVal_QVal_Bool QTuple_String_QVal_QVal_Bool;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_QVal_QVal_Bool_end_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_String_QVal_QVal_Bool_end_TYPEDEF
typedef struct QTuple_QTuple_String_QVal_QVal_Bool_end QTuple_QTuple_String_QVal_QVal_Bool_end;
#endif
#ifndef QUEST_TYPE_QTuple_String_String_QVal_QVal_Bool_TYPEDEF
#define QUEST_TYPE_QTuple_String_String_QVal_QVal_Bool_TYPEDEF
typedef struct QTuple_String_String_QVal_QVal_Bool QTuple_String_String_QVal_QVal_Bool;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_String_QVal_QVal_Bool_end_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_String_String_QVal_QVal_Bool_end_TYPEDEF
typedef struct QTuple_QTuple_String_String_QVal_QVal_Bool_end QTuple_QTuple_String_String_QVal_QVal_Bool_end;
#endif
#ifndef QUEST_TYPE_QOption_phraseDecl_QTupl_64c7a4f990d790c7_TYPEDEF
#define QUEST_TYPE_QOption_phraseDecl_QTupl_64c7a4f990d790c7_TYPEDEF
typedef struct QOption_phraseDecl_QTupl_64c7a4f990d790c7 QOption_phraseDecl_QTupl_64c7a4f990d790c7;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_5915604074019bd9_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_String_Int_5915604074019bd9_TYPEDEF
typedef struct QTuple_QTuple_String_Int_5915604074019bd9 QTuple_QTuple_String_Int_5915604074019bd9;
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_String_QVal_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_Int_QVal_String_QVal_QVal_TYPEDEF
typedef struct QTuple_Int_QVal_String_QVal_QVal QTuple_Int_QVal_String_QVal_QVal;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_2be6d72c360a809a RecGroup0_0_QTuple_Int_S_2be6d72c360a809a;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a_TYPEDEF
typedef struct RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_d00a7583d32d9357_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_d00a7583d32d9357_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self2_d00a7583d32d9357 RecGroup0_0_QTuple_Self2_d00a7583d32d9357;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_56c0b1530a080c74 RecGroup0_0_QTuple_Int_S_56c0b1530a080c74;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75 RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23 RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23;
#endif
#ifndef QUEST_TYPE_QOption_modeOut_modeValue_modeVar_TYPEDEF
#define QUEST_TYPE_QOption_modeOut_modeValue_modeVar_TYPEDEF
typedef struct QOption_modeOut_modeValue_modeVar QOption_modeOut_modeValue_modeVar;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_0fb8912496805194_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_0fb8912496805194_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_Q_0fb8912496805194 RecGroup0_0_QTuple_Int_Q_0fb8912496805194;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6 RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_sigK_4e244b417c5c4821_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QOption_sigK_4e244b417c5c4821_TYPEDEF
typedef struct RecGroup0_0_QOption_sigK_4e244b417c5c4821 RecGroup0_0_QOption_sigK_4e244b417c5c4821;
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_Int_String_QVal_TYPEDEF
typedef struct QTuple_Int_String_QVal QTuple_Int_String_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_String_QVal_end_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_Int_String_QVal_end_TYPEDEF
typedef struct QTuple_QTuple_Int_String_QVal_end QTuple_QTuple_Int_String_QVal_end;
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_TYPEDEF
#define QUEST_TYPE_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_TYPEDEF
typedef struct QTuple_Int_String_QVal_QVal_QVal_Bool_Bool QTuple_Int_String_QVal_QVal_QVal_Bool_Bool;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end_TYPEDEF
typedef struct QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end;
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_Int_QVal_TYPEDEF
typedef struct QTuple_Int_QVal QTuple_Int_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end_TYPEDEF
#define QUEST_TYPE_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end_TYPEDEF
typedef struct QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1_TYPEDEF
typedef struct QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1 QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1;
#endif
#ifndef QUEST_TYPE_QOption_sigKindBinding_Q_4da57efe619e4163_TYPEDEF
#define QUEST_TYPE_QOption_sigKindBinding_Q_4da57efe619e4163_TYPEDEF
typedef struct QOption_sigKindBinding_Q_4da57efe619e4163 QOption_sigKindBinding_Q_4da57efe619e4163;
#endif
#ifndef QUEST_TYPE_QTuple_String_Int_Int_DEFINED
#define QUEST_TYPE_QTuple_String_Int_Int_DEFINED
struct QTuple_String_Int_Int {
    QString * _0;
    QInt _1;
    QInt _2;
};
static_assert(offsetof(struct QTuple_String_Int_Int, _0) == 0, layout_QTuple_String_Int_Int__0);
static_assert(offsetof(struct QTuple_String_Int_Int, _1) == 8, layout_QTuple_String_Int_Int__1);
static_assert(offsetof(struct QTuple_String_Int_Int, _2) == 16, layout_QTuple_String_Int_Int__2);
static_assert(sizeof(struct QTuple_String_Int_Int) == 24, layout_QTuple_String_Int_Int_size);
#endif
#ifndef QUEST_TYPE_QTuple_QVal_DEFINED
#define QUEST_TYPE_QTuple_QVal_DEFINED
struct QTuple_QVal {
    QVal _0;
};
static_assert(offsetof(struct QTuple_QVal, _0) == 0, layout_QTuple_QVal__0);
static_assert(sizeof(struct QTuple_QVal) == 8, layout_QTuple_QVal_size);
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end_DEFINED
struct QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end {
    QTuple_String_Int_Int * _0;
    QTuple_QVal * _1;
};
static_assert(offsetof(struct QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end, _0) == 0, layout_QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end__0);
static_assert(offsetof(struct QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end, _1) == 8, layout_QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end__1);
static_assert(sizeof(struct QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end) == 16, layout_QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end_size);
#endif
#ifndef QUEST_TYPE_QOption_assign_at_bang_c_9d67c602c649263b_DEFINED
#define QUEST_TYPE_QOption_assign_at_bang_c_9d67c602c649263b_DEFINED
struct QOption_assign_at_bang_c_9d67c602c649263b {
    int64_t tag;
};
static_assert(sizeof(struct QOption_assign_at_bang_c_9d67c602c649263b) == 8, layout_QOption_assign_at_bang_c_9d67c602c649263b_size);
#endif
#ifndef QUEST_TYPE_QTuple_Char_DEFINED
#define QUEST_TYPE_QTuple_Char_DEFINED
struct QTuple_Char {
    QCharSlot _0;
};
static_assert(offsetof(struct QTuple_Char, _0) == 0, layout_QTuple_Char__0);
static_assert(sizeof(struct QTuple_Char) == 8, layout_QTuple_Char_size);
#endif
#ifndef QUEST_TYPE_QTuple_Int_DEFINED
#define QUEST_TYPE_QTuple_Int_DEFINED
struct QTuple_Int {
    QInt _0;
};
static_assert(offsetof(struct QTuple_Int, _0) == 0, layout_QTuple_Int__0);
static_assert(sizeof(struct QTuple_Int) == 8, layout_QTuple_Int_size);
#endif
#ifndef QUEST_TYPE_QTuple_Real_DEFINED
#define QUEST_TYPE_QTuple_Real_DEFINED
struct QTuple_Real {
    QReal _0;
};
static_assert(offsetof(struct QTuple_Real, _0) == 0, layout_QTuple_Real__0);
static_assert(sizeof(struct QTuple_Real) == 8, layout_QTuple_Real_size);
#endif
#ifndef QUEST_TYPE_QTuple_String_DEFINED
#define QUEST_TYPE_QTuple_String_DEFINED
struct QTuple_String {
    QString * _0;
};
static_assert(offsetof(struct QTuple_String, _0) == 0, layout_QTuple_String__0);
static_assert(sizeof(struct QTuple_String) == 8, layout_QTuple_String_size);
#endif
#ifndef QUEST_TYPE_QOption_charVal_QTuple_C_858f5528ce3cda86_DEFINED
#define QUEST_TYPE_QOption_charVal_QTuple_C_858f5528ce3cda86_DEFINED
struct QOption_charVal_QTuple_C_858f5528ce3cda86 {
    int64_t tag;
    union {
        struct QOption_charVal_QTuple_C_858f5528ce3cda86_charVal_payload {
            QCharSlot _0;
        } qo_charVal;
        struct QOption_charVal_QTuple_C_858f5528ce3cda86_intVal_payload {
            QInt _0;
        } qo_intVal;
        struct QOption_charVal_QTuple_C_858f5528ce3cda86_realVal_payload {
            QReal _0;
        } qo_realVal;
        struct QOption_charVal_QTuple_C_858f5528ce3cda86_stringVal_payload {
            QString * _0;
        } qo_stringVal;
    } u;
};
static_assert(offsetof(struct QOption_charVal_QTuple_C_858f5528ce3cda86, u.qo_charVal._0) == 8, layout_QOption_charVal_QTuple_C_858f5528ce3cda86_u_qo_charVal__0);
static_assert(offsetof(struct QOption_charVal_QTuple_C_858f5528ce3cda86, u.qo_intVal._0) == 8, layout_QOption_charVal_QTuple_C_858f5528ce3cda86_u_qo_intVal__0);
static_assert(offsetof(struct QOption_charVal_QTuple_C_858f5528ce3cda86, u.qo_realVal._0) == 8, layout_QOption_charVal_QTuple_C_858f5528ce3cda86_u_qo_realVal__0);
static_assert(offsetof(struct QOption_charVal_QTuple_C_858f5528ce3cda86, u.qo_stringVal._0) == 8, layout_QOption_charVal_QTuple_C_858f5528ce3cda86_u_qo_stringVal__0);
static_assert(sizeof(struct QOption_charVal_QTuple_C_858f5528ce3cda86) == 16, layout_QOption_charVal_QTuple_C_858f5528ce3cda86_size);
#endif
#ifndef QUEST_TYPE_QTuple_QOption_assign_at_723595ebb1959a6e_DEFINED
#define QUEST_TYPE_QTuple_QOption_assign_at_723595ebb1959a6e_DEFINED
struct QTuple_QOption_assign_at_723595ebb1959a6e {
    QOption_assign_at_bang_c_9d67c602c649263b * _0;
    QString * _1;
    QOption_charVal_QTuple_C_858f5528ce3cda86 * _2;
    QTuple_String_Int_Int * _3;
};
static_assert(offsetof(struct QTuple_QOption_assign_at_723595ebb1959a6e, _0) == 0, layout_QTuple_QOption_assign_at_723595ebb1959a6e__0);
static_assert(offsetof(struct QTuple_QOption_assign_at_723595ebb1959a6e, _1) == 8, layout_QTuple_QOption_assign_at_723595ebb1959a6e__1);
static_assert(offsetof(struct QTuple_QOption_assign_at_723595ebb1959a6e, _2) == 16, layout_QTuple_QOption_assign_at_723595ebb1959a6e__2);
static_assert(offsetof(struct QTuple_QOption_assign_at_723595ebb1959a6e, _3) == 24, layout_QTuple_QOption_assign_at_723595ebb1959a6e__3);
static_assert(sizeof(struct QTuple_QOption_assign_at_723595ebb1959a6e) == 32, layout_QTuple_QOption_assign_at_723595ebb1959a6e_size);
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QVal_DEFINED
#define QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QVal_DEFINED
struct QTuple_QTuple_String_Int_Int_end_QVal {
    QTuple_String_Int_Int * _0;
    QVal _1;
};
static_assert(offsetof(struct QTuple_QTuple_String_Int_Int_end_QVal, _0) == 0, layout_QTuple_QTuple_String_Int_Int_end_QVal__0);
static_assert(offsetof(struct QTuple_QTuple_String_Int_Int_end_QVal, _1) == 8, layout_QTuple_QTuple_String_Int_Int_end_QVal__1);
static_assert(sizeof(struct QTuple_QTuple_String_Int_Int_end_QVal) == 16, layout_QTuple_QTuple_String_Int_Int_end_QVal_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c_DEFINED
struct RecGroup0_0_QTuple_Strin_9d01f59cb270e31c {
    QString * _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_9d01f59cb270e31c, _0) == 0, layout_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_9d01f59cb270e31c, _1) == 8, layout_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_9d01f59cb270e31c, _2) == 16, layout_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_9d01f59cb270e31c) == 24, layout_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c_size);
#endif
#ifndef QUEST_TYPE_QTuple_String_String_DEFINED
#define QUEST_TYPE_QTuple_String_String_DEFINED
struct QTuple_String_String {
    QString * _0;
    QString * _1;
};
static_assert(offsetof(struct QTuple_String_String, _0) == 0, layout_QTuple_String_String__0);
static_assert(offsetof(struct QTuple_String_String, _1) == 8, layout_QTuple_String_String__1);
static_assert(sizeof(struct QTuple_String_String) == 16, layout_QTuple_String_String_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_d76052ac4845c382_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_d76052ac4845c382_DEFINED
struct RecGroup0_0_QTuple_Self1_d76052ac4845c382 {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_d76052ac4845c382, _0) == 0, layout_RecGroup0_0_QTuple_Self1_d76052ac4845c382__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_d76052ac4845c382) == 8, layout_RecGroup0_0_QTuple_Self1_d76052ac4845c382_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__6296130457467eeb_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__6296130457467eeb_DEFINED
struct RecGroup0_0_QTuple_QVal__6296130457467eeb {
    QVal _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__6296130457467eeb, _0) == 0, layout_RecGroup0_0_QTuple_QVal__6296130457467eeb__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__6296130457467eeb, _1) == 8, layout_RecGroup0_0_QTuple_QVal__6296130457467eeb__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__6296130457467eeb) == 16, layout_RecGroup0_0_QTuple_QVal__6296130457467eeb_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_677fd9955907c104_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_677fd9955907c104_DEFINED
struct RecGroup0_0_QTuple_Self1_677fd9955907c104 {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
    QVal _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_677fd9955907c104, _0) == 0, layout_RecGroup0_0_QTuple_Self1_677fd9955907c104__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_677fd9955907c104, _1) == 8, layout_RecGroup0_0_QTuple_Self1_677fd9955907c104__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_677fd9955907c104) == 16, layout_RecGroup0_0_QTuple_Self1_677fd9955907c104_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_9fa51444ab435999_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_9fa51444ab435999_DEFINED
struct RecGroup0_0_QTuple_Self1_9fa51444ab435999 {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_9fa51444ab435999, _0) == 0, layout_RecGroup0_0_QTuple_Self1_9fa51444ab435999__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_9fa51444ab435999) == 8, layout_RecGroup0_0_QTuple_Self1_9fa51444ab435999_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__49536c8a5b3334ae_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__49536c8a5b3334ae_DEFINED
struct RecGroup0_0_QTuple_QVal__49536c8a5b3334ae {
    QVal _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    QVal _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__49536c8a5b3334ae, _0) == 0, layout_RecGroup0_0_QTuple_QVal__49536c8a5b3334ae__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__49536c8a5b3334ae, _1) == 8, layout_RecGroup0_0_QTuple_QVal__49536c8a5b3334ae__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__49536c8a5b3334ae, _2) == 16, layout_RecGroup0_0_QTuple_QVal__49536c8a5b3334ae__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__49536c8a5b3334ae) == 24, layout_RecGroup0_0_QTuple_QVal__49536c8a5b3334ae_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7_DEFINED
struct RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7 {
    QVal _0;
    QVal _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7, _0) == 0, layout_RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7, _1) == 8, layout_RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7, _2) == 16, layout_RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7) == 24, layout_RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917_DEFINED
struct RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917 {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
    QString * _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917, _0) == 0, layout_RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917, _1) == 8, layout_RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917, _2) == 16, layout_RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917) == 24, layout_RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__512028a68c9e3086_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__512028a68c9e3086_DEFINED
struct RecGroup0_0_QTuple_QVal__512028a68c9e3086 {
    QVal _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__512028a68c9e3086, _0) == 0, layout_RecGroup0_0_QTuple_QVal__512028a68c9e3086__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__512028a68c9e3086) == 8, layout_RecGroup0_0_QTuple_QVal__512028a68c9e3086_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f_DEFINED
struct RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f {
    QString * _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f, _0) == 0, layout_RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f, _1) == 8, layout_RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f, _2) == 16, layout_RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f) == 24, layout_RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b_DEFINED
struct RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b {
    QVal _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b, _0) == 0, layout_RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b) == 8, layout_RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1_DEFINED
struct RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1 {
    QVal _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1, _0) == 0, layout_RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1) == 8, layout_RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__071ada0d0f71da3b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__071ada0d0f71da3b_DEFINED
struct RecGroup0_0_QTuple_QVal__071ada0d0f71da3b {
    QVal _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__071ada0d0f71da3b, _0) == 0, layout_RecGroup0_0_QTuple_QVal__071ada0d0f71da3b__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__071ada0d0f71da3b) == 8, layout_RecGroup0_0_QTuple_QVal__071ada0d0f71da3b_size);
#endif
#ifndef QUEST_TYPE_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_DEFINED
#define QUEST_TYPE_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_DEFINED
struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4 {
    int64_t tag;
    union {
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_kindAll_payload {
            QString * _0;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
        } qo_kindAll;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_kindId_payload {
            QString * _0;
        } qo_kindId;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_kindManifest_payload {
            QString * _0;
            QString * _1;
        } qo_kindManifest;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_kindPower_payload {
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
        } qo_kindPower;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeAll_payload {
            QVal _0;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
        } qo_typeAll;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeApp_payload {
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
            QVal _1;
        } qo_typeApp;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeArray_payload {
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
        } qo_typeArray;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeAuto_payload {
            QVal _0;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
            QVal _2;
        } qo_typeAuto;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeExternal_payload {
            QString * _0;
        } qo_typeExternal;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeFun_payload {
            QVal _0;
            QVal _1;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
        } qo_typeFun;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeInfix_payload {
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
            QString * _1;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
        } qo_typeInfix;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeManifest_payload {
            QString * _0;
            QString * _1;
        } qo_typeManifest;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeOption_payload {
            QVal _0;
        } qo_typeOption;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeOut_payload {
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
        } qo_typeOut;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typePath_payload {
            QVal _0;
        } qo_typePath;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeRec_payload {
            QString * _0;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
        } qo_typeRec;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeRecord_payload {
            QVal _0;
        } qo_typeRecord;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeTuple_payload {
            QVal _0;
        } qo_typeTuple;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeVar_payload {
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
        } qo_typeVar;
        struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_typeVariant_payload {
            QVal _0;
        } qo_typeVariant;
    } u;
};
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_kindAll._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_kindAll__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_kindAll._1) == 16, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_kindAll__1);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_kindAll._2) == 24, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_kindAll__2);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_kindId._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_kindId__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_kindManifest._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_kindManifest__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_kindManifest._1) == 16, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_kindManifest__1);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_kindPower._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_kindPower__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeAll._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeAll__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeAll._1) == 16, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeAll__1);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeApp._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeApp__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeApp._1) == 16, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeApp__1);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeArray._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeArray__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeAuto._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeAuto__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeAuto._1) == 16, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeAuto__1);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeAuto._2) == 24, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeAuto__2);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeExternal._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeExternal__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeFun._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeFun__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeFun._1) == 16, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeFun__1);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeFun._2) == 24, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeFun__2);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeInfix._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeInfix__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeInfix._1) == 16, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeInfix__1);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeInfix._2) == 24, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeInfix__2);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeManifest._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeManifest__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeManifest._1) == 16, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeManifest__1);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeOption._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeOption__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeOut._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeOut__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typePath._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typePath__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeRec._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeRec__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeRec._1) == 16, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeRec__1);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeRec._2) == 24, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeRec__2);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeRecord._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeRecord__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeTuple._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeTuple__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeVar._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeVar__0);
static_assert(offsetof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4, u.qo_typeVariant._0) == 8, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_u_qo_typeVariant__0);
static_assert(sizeof(struct Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4) == 32, layout_Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4_size);
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_DEFINED
#define QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_DEFINED
struct Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 {
    QTuple_String_Int_Int * _0;
    Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4 * _1;
};
static_assert(offsetof(struct Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280, _0) == 0, layout_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280__0);
static_assert(offsetof(struct Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280, _1) == 8, layout_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280__1);
static_assert(sizeof(struct Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280) == 16, layout_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_size);
#endif
#ifndef QUEST_TYPE_QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_DEFINED
#define QUEST_TYPE_QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_DEFINED
struct QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end {
    QString * _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
};
static_assert(offsetof(struct QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end, _0) == 0, layout_QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end__0);
static_assert(offsetof(struct QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end, _1) == 8, layout_QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end__1);
static_assert(sizeof(struct QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end) == 16, layout_QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_d1191cfcc526293b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_d1191cfcc526293b_DEFINED
struct RecGroup0_0_QTuple_Self1_d1191cfcc526293b {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_d1191cfcc526293b, _0) == 0, layout_RecGroup0_0_QTuple_Self1_d1191cfcc526293b__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_d1191cfcc526293b) == 8, layout_RecGroup0_0_QTuple_Self1_d1191cfcc526293b_size);
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_QVal_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_QVal_end_DEFINED
struct QTuple_QTuple_QVal_end {
    QTuple_QVal * _0;
};
static_assert(offsetof(struct QTuple_QTuple_QVal_end, _0) == 0, layout_QTuple_QTuple_QVal_end__0);
static_assert(sizeof(struct QTuple_QTuple_QVal_end) == 8, layout_QTuple_QTuple_QVal_end_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf_DEFINED
struct RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf {
    QString * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
    QVal _2;
    QVal _3;
    QBoolSlot _4;
    QBoolSlot _5;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf, _0) == 0, layout_RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf, _1) == 8, layout_RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf, _2) == 16, layout_RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf, _3) == 24, layout_RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf__3);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf, _4) == 32, layout_RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf__4);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf, _5) == 40, layout_RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf__5);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf) == 48, layout_RecGroup0_0_QTuple_Strin_07a715a2f8e81aaf_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__2d869a01dca091c3_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__2d869a01dca091c3_DEFINED
struct RecGroup0_0_QTuple_QVal__2d869a01dca091c3 {
    QVal _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__2d869a01dca091c3, _0) == 0, layout_RecGroup0_0_QTuple_QVal__2d869a01dca091c3__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__2d869a01dca091c3) == 8, layout_RecGroup0_0_QTuple_QVal__2d869a01dca091c3_size);
#endif
#ifndef QUEST_TYPE_QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3_DEFINED
#define QUEST_TYPE_QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3_DEFINED
struct QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3 {
    QString * _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    QVal _2;
    QVal _3;
    QBoolSlot _4;
    QBoolSlot _5;
};
static_assert(offsetof(struct QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3, _0) == 0, layout_QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3__0);
static_assert(offsetof(struct QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3, _1) == 8, layout_QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3__1);
static_assert(offsetof(struct QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3, _2) == 16, layout_QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3__2);
static_assert(offsetof(struct QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3, _3) == 24, layout_QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3__3);
static_assert(offsetof(struct QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3, _4) == 32, layout_QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3__4);
static_assert(offsetof(struct QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3, _5) == 40, layout_QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3__5);
static_assert(sizeof(struct QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3) == 48, layout_QTuple_String_Rec0_QTupl_ef5a2349b7f1cba3_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_8a5c74d05406195a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_8a5c74d05406195a_DEFINED
struct RecGroup0_0_QTuple_Self1_8a5c74d05406195a {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QVal _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_8a5c74d05406195a, _0) == 0, layout_RecGroup0_0_QTuple_Self1_8a5c74d05406195a__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_8a5c74d05406195a, _1) == 8, layout_RecGroup0_0_QTuple_Self1_8a5c74d05406195a__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_8a5c74d05406195a) == 16, layout_RecGroup0_0_QTuple_Self1_8a5c74d05406195a_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__d48a230e291ac236_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__d48a230e291ac236_DEFINED
struct RecGroup0_0_QTuple_QVal__d48a230e291ac236 {
    QVal _0;
    QVal _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__d48a230e291ac236, _0) == 0, layout_RecGroup0_0_QTuple_QVal__d48a230e291ac236__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__d48a230e291ac236, _1) == 8, layout_RecGroup0_0_QTuple_QVal__d48a230e291ac236__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__d48a230e291ac236) == 16, layout_RecGroup0_0_QTuple_QVal__d48a230e291ac236_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_853cee0c344c1d26_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_853cee0c344c1d26_DEFINED
struct RecGroup0_0_QTuple_Self1_853cee0c344c1d26 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_853cee0c344c1d26, _0) == 0, layout_RecGroup0_0_QTuple_Self1_853cee0c344c1d26__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_853cee0c344c1d26, _1) == 8, layout_RecGroup0_0_QTuple_Self1_853cee0c344c1d26__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_853cee0c344c1d26) == 16, layout_RecGroup0_0_QTuple_Self1_853cee0c344c1d26_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e_DEFINED
struct RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
    QVal _2;
    QVal _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e, _0) == 0, layout_RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e, _1) == 8, layout_RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e, _2) == 16, layout_RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e, _3) == 24, layout_RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e) == 32, layout_RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e_size);
#endif
#ifndef QUEST_TYPE_QTuple_Bool_DEFINED
#define QUEST_TYPE_QTuple_Bool_DEFINED
struct QTuple_Bool {
    QBoolSlot _0;
};
static_assert(offsetof(struct QTuple_Bool, _0) == 0, layout_QTuple_Bool__0);
static_assert(sizeof(struct QTuple_Bool) == 8, layout_QTuple_Bool_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_acc289753a09619d_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_acc289753a09619d_DEFINED
struct RecGroup0_0_QTuple_Self1_acc289753a09619d {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QVal _1;
    QVal _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_acc289753a09619d, _0) == 0, layout_RecGroup0_0_QTuple_Self1_acc289753a09619d__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_acc289753a09619d, _1) == 8, layout_RecGroup0_0_QTuple_Self1_acc289753a09619d__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_acc289753a09619d, _2) == 16, layout_RecGroup0_0_QTuple_Self1_acc289753a09619d__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_acc289753a09619d) == 24, layout_RecGroup0_0_QTuple_Self1_acc289753a09619d_size);
#endif
#ifndef QUEST_TYPE_QTuple_Char_String_DEFINED
#define QUEST_TYPE_QTuple_Char_String_DEFINED
struct QTuple_Char_String {
    QCharSlot _0;
    QString * _1;
};
static_assert(offsetof(struct QTuple_Char_String, _0) == 0, layout_QTuple_Char_String__0);
static_assert(offsetof(struct QTuple_Char_String, _1) == 8, layout_QTuple_Char_String__1);
static_assert(sizeof(struct QTuple_Char_String) == 16, layout_QTuple_Char_String_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148_DEFINED
struct RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148, _0) == 0, layout_RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148) == 8, layout_RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148_size);
#endif
#ifndef QUEST_TYPE_QTuple_String_QVal_DEFINED
#define QUEST_TYPE_QTuple_String_QVal_DEFINED
struct QTuple_String_QVal {
    QString * _0;
    QVal _1;
};
static_assert(offsetof(struct QTuple_String_QVal, _0) == 0, layout_QTuple_String_QVal__0);
static_assert(offsetof(struct QTuple_String_QVal, _1) == 8, layout_QTuple_String_QVal__1);
static_assert(sizeof(struct QTuple_String_QVal) == 16, layout_QTuple_String_QVal_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e_DEFINED
struct RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e {
    QString * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
    QBoolSlot _2;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _3;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _4;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e, _0) == 0, layout_RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e, _1) == 8, layout_RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e, _2) == 16, layout_RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e, _3) == 24, layout_RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e__3);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e, _4) == 32, layout_RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e__4);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e) == 40, layout_RecGroup0_0_QTuple_Strin_fd35eeddf39d3b9e_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f_DEFINED
struct RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f {
    QVal _0;
    QVal _1;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _2;
    QVal _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f, _0) == 0, layout_RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f, _1) == 8, layout_RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f, _2) == 16, layout_RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f, _3) == 24, layout_RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f) == 32, layout_RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f_DEFINED
struct RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
    QVal _2;
    QVal _3;
    QBoolSlot _4;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f, _0) == 0, layout_RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f, _1) == 8, layout_RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f, _2) == 16, layout_RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f, _3) == 24, layout_RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f__3);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f, _4) == 32, layout_RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f__4);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f) == 40, layout_RecGroup0_0_QTuple_Self1_c47e4d7c169cea5f_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc_DEFINED
struct RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc, _0) == 0, layout_RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc, _1) == 8, layout_RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc) == 16, layout_RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c_DEFINED
struct RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c, _0) == 0, layout_RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c, _1) == 8, layout_RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c, _2) == 16, layout_RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c) == 24, layout_RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1f46030b08063a3b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1f46030b08063a3b_DEFINED
struct RecGroup0_0_QTuple_Self1_1f46030b08063a3b {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QString * _1;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_1f46030b08063a3b, _0) == 0, layout_RecGroup0_0_QTuple_Self1_1f46030b08063a3b__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_1f46030b08063a3b, _1) == 8, layout_RecGroup0_0_QTuple_Self1_1f46030b08063a3b__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_1f46030b08063a3b, _2) == 16, layout_RecGroup0_0_QTuple_Self1_1f46030b08063a3b__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_1f46030b08063a3b) == 24, layout_RecGroup0_0_QTuple_Self1_1f46030b08063a3b_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d_DEFINED
struct RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QVal _1;
    QVal _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d, _0) == 0, layout_RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d, _1) == 8, layout_RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d, _2) == 16, layout_RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d) == 24, layout_RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d_size);
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_DEFINED
#define QUEST_TYPE_QTuple_Int_String_DEFINED
struct QTuple_Int_String {
    QInt _0;
    QString * _1;
};
static_assert(offsetof(struct QTuple_Int_String, _0) == 0, layout_QTuple_Int_String__0);
static_assert(offsetof(struct QTuple_Int_String, _1) == 8, layout_QTuple_Int_String__1);
static_assert(sizeof(struct QTuple_Int_String) == 16, layout_QTuple_Int_String_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_413313c0449e9fe5_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_413313c0449e9fe5_DEFINED
struct RecGroup0_0_QTuple_Self1_413313c0449e9fe5 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_413313c0449e9fe5, _0) == 0, layout_RecGroup0_0_QTuple_Self1_413313c0449e9fe5__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_413313c0449e9fe5) == 8, layout_RecGroup0_0_QTuple_Self1_413313c0449e9fe5_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__ad8557cddf17a48a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__ad8557cddf17a48a_DEFINED
struct RecGroup0_0_QTuple_QVal__ad8557cddf17a48a {
    QVal _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    QVal _2;
    QVal _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__ad8557cddf17a48a, _0) == 0, layout_RecGroup0_0_QTuple_QVal__ad8557cddf17a48a__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__ad8557cddf17a48a, _1) == 8, layout_RecGroup0_0_QTuple_QVal__ad8557cddf17a48a__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__ad8557cddf17a48a, _2) == 16, layout_RecGroup0_0_QTuple_QVal__ad8557cddf17a48a__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__ad8557cddf17a48a, _3) == 24, layout_RecGroup0_0_QTuple_QVal__ad8557cddf17a48a__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__ad8557cddf17a48a) == 32, layout_RecGroup0_0_QTuple_QVal__ad8557cddf17a48a_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_6246b784daeb3c0b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_6246b784daeb3c0b_DEFINED
struct RecGroup0_0_QTuple_Self1_6246b784daeb3c0b {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QVal _1;
    QVal _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_6246b784daeb3c0b, _0) == 0, layout_RecGroup0_0_QTuple_Self1_6246b784daeb3c0b__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_6246b784daeb3c0b, _1) == 8, layout_RecGroup0_0_QTuple_Self1_6246b784daeb3c0b__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_6246b784daeb3c0b, _2) == 16, layout_RecGroup0_0_QTuple_Self1_6246b784daeb3c0b__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_6246b784daeb3c0b) == 24, layout_RecGroup0_0_QTuple_Self1_6246b784daeb3c0b_size);
#endif
#ifndef QUEST_TYPE_QTuple_Real_String_DEFINED
#define QUEST_TYPE_QTuple_Real_String_DEFINED
struct QTuple_Real_String {
    QReal _0;
    QString * _1;
};
static_assert(offsetof(struct QTuple_Real_String, _0) == 0, layout_QTuple_Real_String__0);
static_assert(offsetof(struct QTuple_Real_String, _1) == 8, layout_QTuple_Real_String__1);
static_assert(sizeof(struct QTuple_Real_String) == 16, layout_QTuple_Real_String_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__9a786fa8f6027db2_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__9a786fa8f6027db2_DEFINED
struct RecGroup0_0_QTuple_QVal__9a786fa8f6027db2 {
    QVal _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__9a786fa8f6027db2, _0) == 0, layout_RecGroup0_0_QTuple_QVal__9a786fa8f6027db2__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__9a786fa8f6027db2) == 8, layout_RecGroup0_0_QTuple_QVal__9a786fa8f6027db2_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_95c9747fe52645e5_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_95c9747fe52645e5_DEFINED
struct RecGroup0_0_QTuple_Self1_95c9747fe52645e5 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QString * _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_95c9747fe52645e5, _0) == 0, layout_RecGroup0_0_QTuple_Self1_95c9747fe52645e5__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_95c9747fe52645e5, _1) == 8, layout_RecGroup0_0_QTuple_Self1_95c9747fe52645e5__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_95c9747fe52645e5) == 16, layout_RecGroup0_0_QTuple_Self1_95c9747fe52645e5_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_c62e042280c20d5a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_c62e042280c20d5a_DEFINED
struct RecGroup0_0_QTuple_Self1_c62e042280c20d5a {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QVal _1;
    QVal _2;
    QVal _3;
    QVal _4;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_c62e042280c20d5a, _0) == 0, layout_RecGroup0_0_QTuple_Self1_c62e042280c20d5a__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_c62e042280c20d5a, _1) == 8, layout_RecGroup0_0_QTuple_Self1_c62e042280c20d5a__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_c62e042280c20d5a, _2) == 16, layout_RecGroup0_0_QTuple_Self1_c62e042280c20d5a__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_c62e042280c20d5a, _3) == 24, layout_RecGroup0_0_QTuple_Self1_c62e042280c20d5a__3);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_c62e042280c20d5a, _4) == 32, layout_RecGroup0_0_QTuple_Self1_c62e042280c20d5a__4);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_c62e042280c20d5a) == 40, layout_RecGroup0_0_QTuple_Self1_c62e042280c20d5a_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__42d4444a96da9a54_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__42d4444a96da9a54_DEFINED
struct RecGroup0_0_QTuple_QVal__42d4444a96da9a54 {
    QVal _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__42d4444a96da9a54, _0) == 0, layout_RecGroup0_0_QTuple_QVal__42d4444a96da9a54__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__42d4444a96da9a54) == 8, layout_RecGroup0_0_QTuple_QVal__42d4444a96da9a54_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1e8ce851703cfee4_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1e8ce851703cfee4_DEFINED
struct RecGroup0_0_QTuple_Self1_1e8ce851703cfee4 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_1e8ce851703cfee4, _0) == 0, layout_RecGroup0_0_QTuple_Self1_1e8ce851703cfee4__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_1e8ce851703cfee4) == 8, layout_RecGroup0_0_QTuple_Self1_1e8ce851703cfee4_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43_DEFINED
struct RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43 {
    QString * _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    QBoolSlot _2;
    QVal _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43, _0) == 0, layout_RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43, _1) == 8, layout_RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43, _2) == 16, layout_RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43, _3) == 24, layout_RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43) == 32, layout_RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_5baaab61018a4495_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_5baaab61018a4495_DEFINED
struct RecGroup0_0_QTuple_Self1_5baaab61018a4495 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QString * _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_5baaab61018a4495, _0) == 0, layout_RecGroup0_0_QTuple_Self1_5baaab61018a4495__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_5baaab61018a4495, _1) == 8, layout_RecGroup0_0_QTuple_Self1_5baaab61018a4495__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_5baaab61018a4495) == 16, layout_RecGroup0_0_QTuple_Self1_5baaab61018a4495_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_cb7901211af9ed1d_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_cb7901211af9ed1d_DEFINED
struct RecGroup0_0_QTuple_Self1_cb7901211af9ed1d {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_cb7901211af9ed1d, _0) == 0, layout_RecGroup0_0_QTuple_Self1_cb7901211af9ed1d__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self1_cb7901211af9ed1d, _1) == 8, layout_RecGroup0_0_QTuple_Self1_cb7901211af9ed1d__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self1_cb7901211af9ed1d) == 16, layout_RecGroup0_0_QTuple_Self1_cb7901211af9ed1d_size);
#endif
#ifndef QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_DEFINED
#define QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_DEFINED
struct QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
};
static_assert(offsetof(struct QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end, _0) == 0, layout_QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end__0);
static_assert(sizeof(struct QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end) == 8, layout_QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_size);
#endif
#ifndef QUEST_TYPE_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_DEFINED
#define QUEST_TYPE_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_DEFINED
struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a {
    int64_t tag;
    union {
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_declDefKind_payload {
            QString * _0;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
        } qo_declDefKind;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_declExprStmt_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
        } qo_declExprStmt;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_declImport_payload {
            QTuple_QVal * _0;
        } qo_declImport;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_declLetVal_payload {
            QString * _0;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
            QVal _2;
            QVal _3;
            QBoolSlot _4;
            QBoolSlot _5;
        } qo_declLetVal;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_declLetValGroup_payload {
            QVal _0;
        } qo_declLetValGroup;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_declTypeBinding_payload {
            QString * _0;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
            QVal _2;
            QVal _3;
            QBoolSlot _4;
            QBoolSlot _5;
        } qo_declTypeBinding;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_declTypeBindingGroup_payload {
            QVal _0;
        } qo_declTypeBindingGroup;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprApp_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            QVal _1;
        } qo_exprApp;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprArray_payload {
            QVal _0;
            QVal _1;
        } qo_exprArray;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprArrayRep_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
        } qo_exprArrayRep;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprAuto_payload {
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
            QVal _2;
            QVal _3;
        } qo_exprAuto;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprBlock_payload {
            QVal _0;
        } qo_exprBlock;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprBool_payload {
            QBoolSlot _0;
        } qo_exprBool;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprCase_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            QVal _1;
            QVal _2;
        } qo_exprCase;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprChar_payload {
            QCharSlot _0;
            QString * _1;
        } qo_exprChar;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprDerefCell_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
        } qo_exprDerefCell;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprException_payload {
            QString * _0;
            QVal _1;
        } qo_exprException;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprExternal_payload {
            QString * _0;
        } qo_exprExternal;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprFor_payload {
            QString * _0;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
            QBoolSlot _2;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _3;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _4;
        } qo_exprFor;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprFun_payload {
            QVal _0;
            QVal _1;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _2;
            QVal _3;
        } qo_exprFun;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprId_payload {
            QString * _0;
        } qo_exprId;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprIf_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
            QVal _2;
            QVal _3;
            QBoolSlot _4;
        } qo_exprIf;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprIndex_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
        } qo_exprIndex;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprIndexAssign_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _2;
        } qo_exprIndexAssign;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprInfix_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            QString * _1;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _2;
        } qo_exprInfix;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprInspect_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            QVal _1;
            QVal _2;
        } qo_exprInspect;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprInt_payload {
            QInt _0;
            QString * _1;
        } qo_exprInt;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprLoop_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
        } qo_exprLoop;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprOption_payload {
            QVal _0;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
            QVal _2;
            QVal _3;
        } qo_exprOption;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprRaise_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            QVal _1;
            QVal _2;
        } qo_exprRaise;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprReal_payload {
            QReal _0;
            QString * _1;
        } qo_exprReal;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprRecord_payload {
            QVal _0;
        } qo_exprRecord;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprSelect_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            QString * _1;
        } qo_exprSelect;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprString_payload {
            QString * _0;
            QString * _1;
        } qo_exprString;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprTry_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            QVal _1;
            QVal _2;
            QVal _3;
            QVal _4;
        } qo_exprTry;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprTuple_payload {
            QVal _0;
        } qo_exprTuple;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprVarCell_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
        } qo_exprVarCell;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprVariant_payload {
            QString * _0;
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
            QBoolSlot _2;
            QVal _3;
        } qo_exprVariant;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprVariantAssert_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            QString * _1;
        } qo_exprVariantAssert;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprVariantCheck_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            QString * _1;
        } qo_exprVariantCheck;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_exprWhile_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
        } qo_exprWhile;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_kindArg_payload {
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
        } qo_kindArg;
        struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a_typeArg_payload {
            Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
        } qo_typeArg;
    } u;
};
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declDefKind._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declDefKind__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declDefKind._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declDefKind__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declExprStmt._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declExprStmt__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declImport._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declImport__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declLetVal._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declLetVal__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declLetVal._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declLetVal__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declLetVal._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declLetVal__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declLetVal._3) == 32, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declLetVal__3);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declLetVal._4) == 40, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declLetVal__4);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declLetVal._5) == 48, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declLetVal__5);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declLetValGroup._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declLetValGroup__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declTypeBinding._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declTypeBinding__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declTypeBinding._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declTypeBinding__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declTypeBinding._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declTypeBinding__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declTypeBinding._3) == 32, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declTypeBinding__3);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declTypeBinding._4) == 40, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declTypeBinding__4);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declTypeBinding._5) == 48, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declTypeBinding__5);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_declTypeBindingGroup._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_declTypeBindingGroup__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprApp._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprApp__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprApp._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprApp__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprArray._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprArray__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprArray._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprArray__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprArrayRep._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprArrayRep__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprArrayRep._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprArrayRep__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprAuto._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprAuto__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprAuto._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprAuto__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprAuto._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprAuto__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprAuto._3) == 32, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprAuto__3);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprBlock._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprBlock__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprBool._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprBool__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprCase._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprCase__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprCase._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprCase__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprCase._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprCase__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprChar._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprChar__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprChar._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprChar__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprDerefCell._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprDerefCell__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprException._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprException__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprException._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprException__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprExternal._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprExternal__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprFor._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprFor__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprFor._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprFor__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprFor._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprFor__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprFor._3) == 32, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprFor__3);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprFor._4) == 40, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprFor__4);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprFun._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprFun__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprFun._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprFun__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprFun._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprFun__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprFun._3) == 32, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprFun__3);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprId._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprId__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprIf._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprIf__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprIf._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprIf__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprIf._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprIf__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprIf._3) == 32, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprIf__3);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprIf._4) == 40, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprIf__4);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprIndex._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprIndex__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprIndex._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprIndex__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprIndexAssign._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprIndexAssign__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprIndexAssign._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprIndexAssign__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprIndexAssign._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprIndexAssign__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprInfix._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprInfix__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprInfix._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprInfix__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprInfix._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprInfix__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprInspect._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprInspect__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprInspect._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprInspect__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprInspect._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprInspect__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprInt._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprInt__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprInt._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprInt__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprLoop._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprLoop__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprOption._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprOption__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprOption._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprOption__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprOption._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprOption__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprOption._3) == 32, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprOption__3);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprRaise._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprRaise__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprRaise._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprRaise__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprRaise._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprRaise__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprReal._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprReal__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprReal._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprReal__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprRecord._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprRecord__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprSelect._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprSelect__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprSelect._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprSelect__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprString._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprString__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprString._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprString__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprTry._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprTry__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprTry._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprTry__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprTry._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprTry__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprTry._3) == 32, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprTry__3);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprTry._4) == 40, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprTry__4);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprTuple._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprTuple__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprVarCell._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprVarCell__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprVariant._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprVariant__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprVariant._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprVariant__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprVariant._2) == 24, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprVariant__2);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprVariant._3) == 32, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprVariant__3);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprVariantAssert._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprVariantAssert__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprVariantAssert._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprVariantAssert__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprVariantCheck._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprVariantCheck__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprVariantCheck._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprVariantCheck__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprWhile._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprWhile__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_exprWhile._1) == 16, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_exprWhile__1);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_kindArg._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_kindArg__0);
static_assert(offsetof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a, u.qo_typeArg._0) == 8, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_u_qo_typeArg__0);
static_assert(sizeof(struct Rec0_QOption_declDefKind_QTup_631f86f008a9003a) == 56, layout_Rec0_QOption_declDefKind_QTup_631f86f008a9003a_size);
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_DEFINED
#define QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_DEFINED
struct Rec0_QTuple_QTuple_String_Int_dd06083f992c650d {
    QTuple_String_Int_Int * _0;
    Rec0_QOption_declDefKind_QTup_631f86f008a9003a * _1;
};
static_assert(offsetof(struct Rec0_QTuple_QTuple_String_Int_dd06083f992c650d, _0) == 0, layout_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d__0);
static_assert(offsetof(struct Rec0_QTuple_QTuple_String_Int_dd06083f992c650d, _1) == 8, layout_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d__1);
static_assert(sizeof(struct Rec0_QTuple_QTuple_String_Int_dd06083f992c650d) == 16, layout_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_size);
#endif
#ifndef QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end_DEFINED
#define QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end_DEFINED
struct QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
};
static_assert(offsetof(struct QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end, _0) == 0, layout_QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end__0);
static_assert(sizeof(struct QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end) == 8, layout_QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end_size);
#endif
#ifndef QUEST_TYPE_QTuple_String_QVal_QVal_Bool_DEFINED
#define QUEST_TYPE_QTuple_String_QVal_QVal_Bool_DEFINED
struct QTuple_String_QVal_QVal_Bool {
    QString * _0;
    QVal _1;
    QVal _2;
    QBoolSlot _3;
};
static_assert(offsetof(struct QTuple_String_QVal_QVal_Bool, _0) == 0, layout_QTuple_String_QVal_QVal_Bool__0);
static_assert(offsetof(struct QTuple_String_QVal_QVal_Bool, _1) == 8, layout_QTuple_String_QVal_QVal_Bool__1);
static_assert(offsetof(struct QTuple_String_QVal_QVal_Bool, _2) == 16, layout_QTuple_String_QVal_QVal_Bool__2);
static_assert(offsetof(struct QTuple_String_QVal_QVal_Bool, _3) == 24, layout_QTuple_String_QVal_QVal_Bool__3);
static_assert(sizeof(struct QTuple_String_QVal_QVal_Bool) == 32, layout_QTuple_String_QVal_QVal_Bool_size);
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_QVal_QVal_Bool_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_String_QVal_QVal_Bool_end_DEFINED
struct QTuple_QTuple_String_QVal_QVal_Bool_end {
    QTuple_String_QVal_QVal_Bool * _0;
};
static_assert(offsetof(struct QTuple_QTuple_String_QVal_QVal_Bool_end, _0) == 0, layout_QTuple_QTuple_String_QVal_QVal_Bool_end__0);
static_assert(sizeof(struct QTuple_QTuple_String_QVal_QVal_Bool_end) == 8, layout_QTuple_QTuple_String_QVal_QVal_Bool_end_size);
#endif
#ifndef QUEST_TYPE_QTuple_String_String_QVal_QVal_Bool_DEFINED
#define QUEST_TYPE_QTuple_String_String_QVal_QVal_Bool_DEFINED
struct QTuple_String_String_QVal_QVal_Bool {
    QString * _0;
    QString * _1;
    QVal _2;
    QVal _3;
    QBoolSlot _4;
};
static_assert(offsetof(struct QTuple_String_String_QVal_QVal_Bool, _0) == 0, layout_QTuple_String_String_QVal_QVal_Bool__0);
static_assert(offsetof(struct QTuple_String_String_QVal_QVal_Bool, _1) == 8, layout_QTuple_String_String_QVal_QVal_Bool__1);
static_assert(offsetof(struct QTuple_String_String_QVal_QVal_Bool, _2) == 16, layout_QTuple_String_String_QVal_QVal_Bool__2);
static_assert(offsetof(struct QTuple_String_String_QVal_QVal_Bool, _3) == 24, layout_QTuple_String_String_QVal_QVal_Bool__3);
static_assert(offsetof(struct QTuple_String_String_QVal_QVal_Bool, _4) == 32, layout_QTuple_String_String_QVal_QVal_Bool__4);
static_assert(sizeof(struct QTuple_String_String_QVal_QVal_Bool) == 40, layout_QTuple_String_String_QVal_QVal_Bool_size);
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_String_QVal_QVal_Bool_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_String_String_QVal_QVal_Bool_end_DEFINED
struct QTuple_QTuple_String_String_QVal_QVal_Bool_end {
    QTuple_String_String_QVal_QVal_Bool * _0;
};
static_assert(offsetof(struct QTuple_QTuple_String_String_QVal_QVal_Bool_end, _0) == 0, layout_QTuple_QTuple_String_String_QVal_QVal_Bool_end__0);
static_assert(sizeof(struct QTuple_QTuple_String_String_QVal_QVal_Bool_end) == 8, layout_QTuple_QTuple_String_String_QVal_QVal_Bool_end_size);
#endif
#ifndef QUEST_TYPE_QOption_phraseDecl_QTupl_64c7a4f990d790c7_DEFINED
#define QUEST_TYPE_QOption_phraseDecl_QTupl_64c7a4f990d790c7_DEFINED
struct QOption_phraseDecl_QTupl_64c7a4f990d790c7 {
    int64_t tag;
    union {
        struct QOption_phraseDecl_QTupl_64c7a4f990d790c7_phraseDecl_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
        } qo_phraseDecl;
        struct QOption_phraseDecl_QTupl_64c7a4f990d790c7_phraseExpr_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
        } qo_phraseExpr;
        struct QOption_phraseDecl_QTupl_64c7a4f990d790c7_phraseImport_payload {
            QTuple_QVal * _0;
        } qo_phraseImport;
        struct QOption_phraseDecl_QTupl_64c7a4f990d790c7_phraseInterface_payload {
            QTuple_String_QVal_QVal_Bool * _0;
        } qo_phraseInterface;
        struct QOption_phraseDecl_QTupl_64c7a4f990d790c7_phraseModule_payload {
            QTuple_String_String_QVal_QVal_Bool * _0;
        } qo_phraseModule;
    } u;
};
static_assert(offsetof(struct QOption_phraseDecl_QTupl_64c7a4f990d790c7, u.qo_phraseDecl._0) == 8, layout_QOption_phraseDecl_QTupl_64c7a4f990d790c7_u_qo_phraseDecl__0);
static_assert(offsetof(struct QOption_phraseDecl_QTupl_64c7a4f990d790c7, u.qo_phraseExpr._0) == 8, layout_QOption_phraseDecl_QTupl_64c7a4f990d790c7_u_qo_phraseExpr__0);
static_assert(offsetof(struct QOption_phraseDecl_QTupl_64c7a4f990d790c7, u.qo_phraseImport._0) == 8, layout_QOption_phraseDecl_QTupl_64c7a4f990d790c7_u_qo_phraseImport__0);
static_assert(offsetof(struct QOption_phraseDecl_QTupl_64c7a4f990d790c7, u.qo_phraseInterface._0) == 8, layout_QOption_phraseDecl_QTupl_64c7a4f990d790c7_u_qo_phraseInterface__0);
static_assert(offsetof(struct QOption_phraseDecl_QTupl_64c7a4f990d790c7, u.qo_phraseModule._0) == 8, layout_QOption_phraseDecl_QTupl_64c7a4f990d790c7_u_qo_phraseModule__0);
static_assert(sizeof(struct QOption_phraseDecl_QTupl_64c7a4f990d790c7) == 16, layout_QOption_phraseDecl_QTupl_64c7a4f990d790c7_size);
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_5915604074019bd9_DEFINED
#define QUEST_TYPE_QTuple_QTuple_String_Int_5915604074019bd9_DEFINED
struct QTuple_QTuple_String_Int_5915604074019bd9 {
    QTuple_String_Int_Int * _0;
    QOption_phraseDecl_QTupl_64c7a4f990d790c7 * _1;
};
static_assert(offsetof(struct QTuple_QTuple_String_Int_5915604074019bd9, _0) == 0, layout_QTuple_QTuple_String_Int_5915604074019bd9__0);
static_assert(offsetof(struct QTuple_QTuple_String_Int_5915604074019bd9, _1) == 8, layout_QTuple_QTuple_String_Int_5915604074019bd9__1);
static_assert(sizeof(struct QTuple_QTuple_String_Int_5915604074019bd9) == 16, layout_QTuple_QTuple_String_Int_5915604074019bd9_size);
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_String_QVal_QVal_DEFINED
#define QUEST_TYPE_QTuple_Int_QVal_String_QVal_QVal_DEFINED
struct QTuple_Int_QVal_String_QVal_QVal {
    QInt _0;
    QVal _1;
    QString * _2;
    QVal _3;
    QVal _4;
};
static_assert(offsetof(struct QTuple_Int_QVal_String_QVal_QVal, _0) == 0, layout_QTuple_Int_QVal_String_QVal_QVal__0);
static_assert(offsetof(struct QTuple_Int_QVal_String_QVal_QVal, _1) == 8, layout_QTuple_Int_QVal_String_QVal_QVal__1);
static_assert(offsetof(struct QTuple_Int_QVal_String_QVal_QVal, _2) == 16, layout_QTuple_Int_QVal_String_QVal_QVal__2);
static_assert(offsetof(struct QTuple_Int_QVal_String_QVal_QVal, _3) == 24, layout_QTuple_Int_QVal_String_QVal_QVal__3);
static_assert(offsetof(struct QTuple_Int_QVal_String_QVal_QVal, _4) == 32, layout_QTuple_Int_QVal_String_QVal_QVal__4);
static_assert(sizeof(struct QTuple_Int_QVal_String_QVal_QVal) == 40, layout_QTuple_Int_QVal_String_QVal_QVal_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a_DEFINED
struct RecGroup0_0_QTuple_Int_S_2be6d72c360a809a {
    QInt _0;
    QString * _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_2be6d72c360a809a, _0) == 0, layout_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_2be6d72c360a809a, _1) == 8, layout_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_2be6d72c360a809a, _2) == 16, layout_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Int_S_2be6d72c360a809a) == 24, layout_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a_DEFINED
struct RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a {
    RecGroup0_0_QTuple_Int_S_2be6d72c360a809a * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a, _0) == 0, layout_RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a) == 8, layout_RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_d00a7583d32d9357_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_d00a7583d32d9357_DEFINED
struct RecGroup0_0_QTuple_Self2_d00a7583d32d9357 {
    RecGroup0_0_QTuple_Int_S_2be6d72c360a809a * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self2_d00a7583d32d9357, _0) == 0, layout_RecGroup0_0_QTuple_Self2_d00a7583d32d9357__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self2_d00a7583d32d9357) == 8, layout_RecGroup0_0_QTuple_Self2_d00a7583d32d9357_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74_DEFINED
struct RecGroup0_0_QTuple_Int_S_56c0b1530a080c74 {
    QInt _0;
    QString * _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
    QVal _3;
    QVal _4;
    QBoolSlot _5;
    QBoolSlot _6;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_56c0b1530a080c74, _0) == 0, layout_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_56c0b1530a080c74, _1) == 8, layout_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_56c0b1530a080c74, _2) == 16, layout_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_56c0b1530a080c74, _3) == 24, layout_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74__3);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_56c0b1530a080c74, _4) == 32, layout_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74__4);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_56c0b1530a080c74, _5) == 40, layout_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74__5);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_56c0b1530a080c74, _6) == 48, layout_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74__6);
static_assert(sizeof(struct RecGroup0_0_QTuple_Int_S_56c0b1530a080c74) == 56, layout_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75_DEFINED
struct RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75 {
    RecGroup0_0_QTuple_Int_S_56c0b1530a080c74 * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75, _0) == 0, layout_RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75) == 8, layout_RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23_DEFINED
struct RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23 {
    QInt _0;
    QVal _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23, _0) == 0, layout_RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23, _1) == 8, layout_RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23) == 16, layout_RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23_size);
#endif
#ifndef QUEST_TYPE_QOption_modeOut_modeValue_modeVar_DEFINED
#define QUEST_TYPE_QOption_modeOut_modeValue_modeVar_DEFINED
struct QOption_modeOut_modeValue_modeVar {
    int64_t tag;
};
static_assert(sizeof(struct QOption_modeOut_modeValue_modeVar) == 8, layout_QOption_modeOut_modeValue_modeVar_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_0fb8912496805194_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_0fb8912496805194_DEFINED
struct RecGroup0_0_QTuple_Int_Q_0fb8912496805194 {
    QInt _0;
    QVal _1;
    QVal _2;
    QOption_modeOut_modeValue_modeVar * _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_0fb8912496805194, _0) == 0, layout_RecGroup0_0_QTuple_Int_Q_0fb8912496805194__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_0fb8912496805194, _1) == 8, layout_RecGroup0_0_QTuple_Int_Q_0fb8912496805194__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_0fb8912496805194, _2) == 16, layout_RecGroup0_0_QTuple_Int_Q_0fb8912496805194__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_0fb8912496805194, _3) == 24, layout_RecGroup0_0_QTuple_Int_Q_0fb8912496805194__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_Int_Q_0fb8912496805194) == 32, layout_RecGroup0_0_QTuple_Int_Q_0fb8912496805194_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6_DEFINED
struct RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6 {
    RecGroup0_0_QTuple_Int_Q_0fb8912496805194 * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6, _0) == 0, layout_RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6) == 8, layout_RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_sigK_4e244b417c5c4821_DEFINED
#define QUEST_TYPE_RecGroup0_0_QOption_sigK_4e244b417c5c4821_DEFINED
struct RecGroup0_0_QOption_sigK_4e244b417c5c4821 {
    int64_t tag;
    union {
        struct RecGroup0_0_QOption_sigK_4e244b417c5c4821_sigKindBinding_payload {
            RecGroup0_0_QTuple_Int_S_2be6d72c360a809a * _0;
        } qo_sigKindBinding;
        struct RecGroup0_0_QOption_sigK_4e244b417c5c4821_sigType_payload {
            RecGroup0_0_QTuple_Int_S_2be6d72c360a809a * _0;
        } qo_sigType;
        struct RecGroup0_0_QOption_sigK_4e244b417c5c4821_sigTypeBinding_payload {
            RecGroup0_0_QTuple_Int_S_56c0b1530a080c74 * _0;
        } qo_sigTypeBinding;
        struct RecGroup0_0_QOption_sigK_4e244b417c5c4821_sigTypeBindingGroup_payload {
            QInt _0;
            QVal _1;
        } qo_sigTypeBindingGroup;
        struct RecGroup0_0_QOption_sigK_4e244b417c5c4821_sigValue_payload {
            RecGroup0_0_QTuple_Int_Q_0fb8912496805194 * _0;
        } qo_sigValue;
    } u;
};
static_assert(offsetof(struct RecGroup0_0_QOption_sigK_4e244b417c5c4821, u.qo_sigKindBinding._0) == 8, layout_RecGroup0_0_QOption_sigK_4e244b417c5c4821_u_qo_sigKindBinding__0);
static_assert(offsetof(struct RecGroup0_0_QOption_sigK_4e244b417c5c4821, u.qo_sigType._0) == 8, layout_RecGroup0_0_QOption_sigK_4e244b417c5c4821_u_qo_sigType__0);
static_assert(offsetof(struct RecGroup0_0_QOption_sigK_4e244b417c5c4821, u.qo_sigTypeBinding._0) == 8, layout_RecGroup0_0_QOption_sigK_4e244b417c5c4821_u_qo_sigTypeBinding__0);
static_assert(offsetof(struct RecGroup0_0_QOption_sigK_4e244b417c5c4821, u.qo_sigTypeBindingGroup._0) == 8, layout_RecGroup0_0_QOption_sigK_4e244b417c5c4821_u_qo_sigTypeBindingGroup__0);
static_assert(offsetof(struct RecGroup0_0_QOption_sigK_4e244b417c5c4821, u.qo_sigTypeBindingGroup._1) == 16, layout_RecGroup0_0_QOption_sigK_4e244b417c5c4821_u_qo_sigTypeBindingGroup__1);
static_assert(offsetof(struct RecGroup0_0_QOption_sigK_4e244b417c5c4821, u.qo_sigValue._0) == 8, layout_RecGroup0_0_QOption_sigK_4e244b417c5c4821_u_qo_sigValue__0);
static_assert(sizeof(struct RecGroup0_0_QOption_sigK_4e244b417c5c4821) == 24, layout_RecGroup0_0_QOption_sigK_4e244b417c5c4821_size);
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_DEFINED
#define QUEST_TYPE_QTuple_Int_String_QVal_DEFINED
struct QTuple_Int_String_QVal {
    QInt _0;
    QString * _1;
    QVal _2;
};
static_assert(offsetof(struct QTuple_Int_String_QVal, _0) == 0, layout_QTuple_Int_String_QVal__0);
static_assert(offsetof(struct QTuple_Int_String_QVal, _1) == 8, layout_QTuple_Int_String_QVal__1);
static_assert(offsetof(struct QTuple_Int_String_QVal, _2) == 16, layout_QTuple_Int_String_QVal__2);
static_assert(sizeof(struct QTuple_Int_String_QVal) == 24, layout_QTuple_Int_String_QVal_size);
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_String_QVal_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_Int_String_QVal_end_DEFINED
struct QTuple_QTuple_Int_String_QVal_end {
    QTuple_Int_String_QVal * _0;
};
static_assert(offsetof(struct QTuple_QTuple_Int_String_QVal_end, _0) == 0, layout_QTuple_QTuple_Int_String_QVal_end__0);
static_assert(sizeof(struct QTuple_QTuple_Int_String_QVal_end) == 8, layout_QTuple_QTuple_Int_String_QVal_end_size);
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_DEFINED
#define QUEST_TYPE_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_DEFINED
struct QTuple_Int_String_QVal_QVal_QVal_Bool_Bool {
    QInt _0;
    QString * _1;
    QVal _2;
    QVal _3;
    QVal _4;
    QBoolSlot _5;
    QBoolSlot _6;
};
static_assert(offsetof(struct QTuple_Int_String_QVal_QVal_QVal_Bool_Bool, _0) == 0, layout_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool__0);
static_assert(offsetof(struct QTuple_Int_String_QVal_QVal_QVal_Bool_Bool, _1) == 8, layout_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool__1);
static_assert(offsetof(struct QTuple_Int_String_QVal_QVal_QVal_Bool_Bool, _2) == 16, layout_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool__2);
static_assert(offsetof(struct QTuple_Int_String_QVal_QVal_QVal_Bool_Bool, _3) == 24, layout_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool__3);
static_assert(offsetof(struct QTuple_Int_String_QVal_QVal_QVal_Bool_Bool, _4) == 32, layout_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool__4);
static_assert(offsetof(struct QTuple_Int_String_QVal_QVal_QVal_Bool_Bool, _5) == 40, layout_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool__5);
static_assert(offsetof(struct QTuple_Int_String_QVal_QVal_QVal_Bool_Bool, _6) == 48, layout_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool__6);
static_assert(sizeof(struct QTuple_Int_String_QVal_QVal_QVal_Bool_Bool) == 56, layout_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_size);
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end_DEFINED
struct QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end {
    QTuple_Int_String_QVal_QVal_QVal_Bool_Bool * _0;
};
static_assert(offsetof(struct QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end, _0) == 0, layout_QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end__0);
static_assert(sizeof(struct QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end) == 8, layout_QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end_size);
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_DEFINED
#define QUEST_TYPE_QTuple_Int_QVal_DEFINED
struct QTuple_Int_QVal {
    QInt _0;
    QVal _1;
};
static_assert(offsetof(struct QTuple_Int_QVal, _0) == 0, layout_QTuple_Int_QVal__0);
static_assert(offsetof(struct QTuple_Int_QVal, _1) == 8, layout_QTuple_Int_QVal__1);
static_assert(sizeof(struct QTuple_Int_QVal) == 16, layout_QTuple_Int_QVal_size);
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end_DEFINED
#define QUEST_TYPE_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end_DEFINED
struct QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end {
    QInt _0;
    QVal _1;
    QVal _2;
    QOption_modeOut_modeValue_modeVar * _3;
};
static_assert(offsetof(struct QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end, _0) == 0, layout_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end__0);
static_assert(offsetof(struct QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end, _1) == 8, layout_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end__1);
static_assert(offsetof(struct QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end, _2) == 16, layout_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end__2);
static_assert(offsetof(struct QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end, _3) == 24, layout_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end__3);
static_assert(sizeof(struct QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end) == 32, layout_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end_size);
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1_DEFINED
#define QUEST_TYPE_QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1_DEFINED
struct QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1 {
    QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end * _0;
};
static_assert(offsetof(struct QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1, _0) == 0, layout_QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1__0);
static_assert(sizeof(struct QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1) == 8, layout_QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1_size);
#endif
#ifndef QUEST_TYPE_QOption_sigKindBinding_Q_4da57efe619e4163_DEFINED
#define QUEST_TYPE_QOption_sigKindBinding_Q_4da57efe619e4163_DEFINED
struct QOption_sigKindBinding_Q_4da57efe619e4163 {
    int64_t tag;
    union {
        struct QOption_sigKindBinding_Q_4da57efe619e4163_sigKindBinding_payload {
            QTuple_Int_String_QVal * _0;
        } qo_sigKindBinding;
        struct QOption_sigKindBinding_Q_4da57efe619e4163_sigType_payload {
            QTuple_Int_String_QVal * _0;
        } qo_sigType;
        struct QOption_sigKindBinding_Q_4da57efe619e4163_sigTypeBinding_payload {
            QTuple_Int_String_QVal_QVal_QVal_Bool_Bool * _0;
        } qo_sigTypeBinding;
        struct QOption_sigKindBinding_Q_4da57efe619e4163_sigTypeBindingGroup_payload {
            QInt _0;
            QVal _1;
        } qo_sigTypeBindingGroup;
        struct QOption_sigKindBinding_Q_4da57efe619e4163_sigValue_payload {
            QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end * _0;
        } qo_sigValue;
    } u;
};
static_assert(offsetof(struct QOption_sigKindBinding_Q_4da57efe619e4163, u.qo_sigKindBinding._0) == 8, layout_QOption_sigKindBinding_Q_4da57efe619e4163_u_qo_sigKindBinding__0);
static_assert(offsetof(struct QOption_sigKindBinding_Q_4da57efe619e4163, u.qo_sigType._0) == 8, layout_QOption_sigKindBinding_Q_4da57efe619e4163_u_qo_sigType__0);
static_assert(offsetof(struct QOption_sigKindBinding_Q_4da57efe619e4163, u.qo_sigTypeBinding._0) == 8, layout_QOption_sigKindBinding_Q_4da57efe619e4163_u_qo_sigTypeBinding__0);
static_assert(offsetof(struct QOption_sigKindBinding_Q_4da57efe619e4163, u.qo_sigTypeBindingGroup._0) == 8, layout_QOption_sigKindBinding_Q_4da57efe619e4163_u_qo_sigTypeBindingGroup__0);
static_assert(offsetof(struct QOption_sigKindBinding_Q_4da57efe619e4163, u.qo_sigTypeBindingGroup._1) == 16, layout_QOption_sigKindBinding_Q_4da57efe619e4163_u_qo_sigTypeBindingGroup__1);
static_assert(offsetof(struct QOption_sigKindBinding_Q_4da57efe619e4163, u.qo_sigValue._0) == 8, layout_QOption_sigKindBinding_Q_4da57efe619e4163_u_qo_sigValue__0);
static_assert(sizeof(struct QOption_sigKindBinding_Q_4da57efe619e4163) == 24, layout_QOption_sigKindBinding_Q_4da57efe619e4163_size);
#endif
typedef QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end * (*quest_sig_questlang__syntax__Parser_parseProgram)(QVal toks, QVal sm, QVal bag);
typedef Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * (*quest_sig_questlang__syntax__Parser_parseType)(QVal toks, QVal sm, QVal bag);
typedef Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * (*quest_sig_questlang__syntax__Parser_parseKind)(QVal toks, QVal sm, QVal bag);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Parser_parseValue)(QVal toks, QVal sm, QVal bag);
#ifdef __cplusplus
}
#endif
#endif
