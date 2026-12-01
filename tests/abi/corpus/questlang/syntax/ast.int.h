#ifndef QUEST_INTF_QUESTLANG__SYNTAX__AST_H
#define QUEST_INTF_QUESTLANG__SYNTAX__AST_H
#include "quest_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "questlang/common/location.int.h"
#include "collections/vector.int.h"
#include "util/maybe.int.h"
#ifndef QUEST_TYPE_QOption_modeOut_modeValue_modeVar_TYPEDEF
#define QUEST_TYPE_QOption_modeOut_modeValue_modeVar_TYPEDEF
typedef struct QOption_modeOut_modeValue_modeVar QOption_modeOut_modeValue_modeVar;
#endif
#ifndef QUEST_TYPE_QTuple_String_Int_Int_TYPEDEF
#define QUEST_TYPE_QTuple_String_Int_Int_TYPEDEF
typedef struct QTuple_String_Int_Int QTuple_String_Int_Int;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QVal_TYPEDEF
typedef struct QTuple_QTuple_String_Int_Int_end_QVal QTuple_QTuple_String_Int_Int_end_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_Int_String_QVal_TYPEDEF
typedef struct QTuple_Int_String_QVal QTuple_Int_String_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_Q_fd5a88cf27b6eb4d_TYPEDEF
#define QUEST_TYPE_QTuple_Int_String_QVal_Q_fd5a88cf27b6eb4d_TYPEDEF
typedef struct QTuple_Int_String_QVal_Q_fd5a88cf27b6eb4d QTuple_Int_String_QVal_Q_fd5a88cf27b6eb4d;
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end_TYPEDEF
#define QUEST_TYPE_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end_TYPEDEF
typedef struct QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end;
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_Bool_TYPEDEF
#define QUEST_TYPE_QTuple_Int_String_QVal_Bool_TYPEDEF
typedef struct QTuple_Int_String_QVal_Bool QTuple_Int_String_QVal_Bool;
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_TYPEDEF
#define QUEST_TYPE_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_TYPEDEF
typedef struct QTuple_Int_String_QVal_QVal_QVal_Bool_Bool QTuple_Int_String_QVal_QVal_QVal_Bool_Bool;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_String_QVal_end_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_Int_String_QVal_end_TYPEDEF
typedef struct QTuple_QTuple_Int_String_QVal_end QTuple_QTuple_Int_String_QVal_end;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end_TYPEDEF
typedef struct QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end;
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_Int_QVal_TYPEDEF
typedef struct QTuple_Int_QVal QTuple_Int_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1_TYPEDEF
typedef struct QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1 QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1;
#endif
#ifndef QUEST_TYPE_QOption_sigKindBinding_Q_4da57efe619e4163_TYPEDEF
#define QUEST_TYPE_QOption_sigKindBinding_Q_4da57efe619e4163_TYPEDEF
typedef struct QOption_sigKindBinding_Q_4da57efe619e4163 QOption_sigKindBinding_Q_4da57efe619e4163;
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_TYPEDEF
#define QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_TYPEDEF
typedef struct Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_9d01f59cb270e31c RecGroup0_0_QTuple_Strin_9d01f59cb270e31c;
#endif
#ifndef QUEST_TYPE_QTuple_String_TYPEDEF
#define QUEST_TYPE_QTuple_String_TYPEDEF
typedef struct QTuple_String QTuple_String;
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
#ifndef QUEST_TYPE_QTuple_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_QVal_TYPEDEF
typedef struct QTuple_QVal QTuple_QVal;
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
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_2be6d72c360a809a RecGroup0_0_QTuple_Int_S_2be6d72c360a809a;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_9f007d791653f8a0_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_9f007d791653f8a0_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_9f007d791653f8a0 RecGroup0_0_QTuple_Int_S_9f007d791653f8a0;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_0fb8912496805194_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_0fb8912496805194_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_Q_0fb8912496805194 RecGroup0_0_QTuple_Int_Q_0fb8912496805194;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_9ff9585dd701e1ca_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_9ff9585dd701e1ca_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_9ff9585dd701e1ca RecGroup0_0_QTuple_Int_S_9ff9585dd701e1ca;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_c4b22a6b568453f2_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_c4b22a6b568453f2_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_c4b22a6b568453f2 RecGroup0_0_QTuple_Int_S_c4b22a6b568453f2;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_56c0b1530a080c74_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_56c0b1530a080c74 RecGroup0_0_QTuple_Int_S_56c0b1530a080c74;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a_TYPEDEF
typedef struct RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_d00a7583d32d9357_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_d00a7583d32d9357_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self2_d00a7583d32d9357 RecGroup0_0_QTuple_Self2_d00a7583d32d9357;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75 RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23 RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6 RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_sigK_4e244b417c5c4821_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QOption_sigK_4e244b417c5c4821_TYPEDEF
typedef struct RecGroup0_0_QOption_sigK_4e244b417c5c4821 RecGroup0_0_QOption_sigK_4e244b417c5c4821;
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_QOption_modeOut_modeValue_modeVar_end_TYPEDEF
#define QUEST_TYPE_QTuple_Int_String_QVal_QOption_modeOut_modeValue_modeVar_end_TYPEDEF
typedef struct QTuple_Int_String_QVal_QOption_modeOut_modeValue_modeVar_end QTuple_Int_String_QVal_QOption_modeOut_modeValue_modeVar_end;
#endif
#ifndef QUEST_TYPE_QTuple_String_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_String_QVal_TYPEDEF
typedef struct QTuple_String_QVal QTuple_String_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_String_QVal_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_Int_QVal_String_QVal_QVal_TYPEDEF
typedef struct QTuple_Int_QVal_String_QVal_QVal QTuple_Int_QVal_String_QVal_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_QVal_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_QVal_QVal_TYPEDEF
typedef struct QTuple_QVal_QVal QTuple_QVal_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_QVal_QVal_Bool_TYPEDEF
#define QUEST_TYPE_QTuple_Int_QVal_QVal_QVal_Bool_TYPEDEF
typedef struct QTuple_Int_QVal_QVal_QVal_Bool QTuple_Int_QVal_QVal_QVal_Bool;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_QVal_QVal_QVal_Bool_end_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_Int_QVal_QVal_QVal_Bool_end_TYPEDEF
typedef struct QTuple_QTuple_Int_QVal_QVal_QVal_Bool_end QTuple_QTuple_Int_QVal_QVal_QVal_Bool_end;
#endif
#ifndef QUEST_TYPE_QOption_fieldDecl_QTuple_b40d011788869715_TYPEDEF
#define QUEST_TYPE_QOption_fieldDecl_QTuple_b40d011788869715_TYPEDEF
typedef struct QOption_fieldDecl_QTuple_b40d011788869715 QOption_fieldDecl_QTuple_b40d011788869715;
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_QVal_QVal_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_Int_QVal_QVal_QVal_QVal_TYPEDEF
typedef struct QTuple_Int_QVal_QVal_QVal_QVal QTuple_Int_QVal_QVal_QVal_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_Int_Rec0_QTuple_Q_d966f6aadf76a6f0_TYPEDEF
#define QUEST_TYPE_QTuple_Int_Rec0_QTuple_Q_d966f6aadf76a6f0_TYPEDEF
typedef struct QTuple_Int_Rec0_QTuple_Q_d966f6aadf76a6f0 QTuple_Int_Rec0_QTuple_Q_d966f6aadf76a6f0;
#endif
#ifndef QUEST_TYPE_QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_TYPEDEF
#define QUEST_TYPE_QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_TYPEDEF
typedef struct QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end;
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_TYPEDEF
#define QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_TYPEDEF
typedef struct Rec0_QTuple_QTuple_String_Int_dd06083f992c650d Rec0_QTuple_QTuple_String_Int_dd06083f992c650d;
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
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_7849cbf59e1a1ce1_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_7849cbf59e1a1ce1_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_7849cbf59e1a1ce1 RecGroup0_0_QTuple_Self1_7849cbf59e1a1ce1;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_6b5a4f68bf113776_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_6b5a4f68bf113776_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_Q_6b5a4f68bf113776 RecGroup0_0_QTuple_Int_Q_6b5a4f68bf113776;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_bbeebf7d40891818_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_bbeebf7d40891818_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_bbeebf7d40891818 RecGroup0_0_QTuple_Self1_bbeebf7d40891818;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_f002cffd35a8d89e_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_f002cffd35a8d89e_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_Q_f002cffd35a8d89e RecGroup0_0_QTuple_Int_Q_f002cffd35a8d89e;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_92d8448b89bea116_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_92d8448b89bea116_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self2_92d8448b89bea116 RecGroup0_0_QTuple_Self2_92d8448b89bea116;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_fiel_c3a1563261864742_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QOption_fiel_c3a1563261864742_TYPEDEF
typedef struct RecGroup0_0_QOption_fiel_c3a1563261864742 RecGroup0_0_QOption_fiel_c3a1563261864742;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_a9964472c4144d18_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_a9964472c4144d18_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_a9964472c4144d18 RecGroup0_0_QTuple_Int_S_a9964472c4144d18;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_e427e045ae44537b_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_e427e045ae44537b_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_Q_e427e045ae44537b RecGroup0_0_QTuple_Int_Q_e427e045ae44537b;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_R_15c4413b6137612b_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_R_15c4413b6137612b_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_R_15c4413b6137612b RecGroup0_0_QTuple_Int_R_15c4413b6137612b;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_03773ee8d28de7d7_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_03773ee8d28de7d7_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_03773ee8d28de7d7 RecGroup0_0_QTuple_Int_S_03773ee8d28de7d7;
#endif
#ifndef QUEST_TYPE_QTuple_String_QVal_QVal_Bool_TYPEDEF
#define QUEST_TYPE_QTuple_String_QVal_QVal_Bool_TYPEDEF
typedef struct QTuple_String_QVal_QVal_Bool QTuple_String_QVal_QVal_Bool;
#endif
#ifndef QUEST_TYPE_QTuple_String_String_QVal_QVal_Bool_TYPEDEF
#define QUEST_TYPE_QTuple_String_String_QVal_QVal_Bool_TYPEDEF
typedef struct QTuple_String_String_QVal_QVal_Bool QTuple_String_String_QVal_QVal_Bool;
#endif
#ifndef QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end_TYPEDEF
#define QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end_TYPEDEF
typedef struct QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_QVal_QVal_Bool_end_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_String_QVal_QVal_Bool_end_TYPEDEF
typedef struct QTuple_QTuple_String_QVal_QVal_Bool_end QTuple_QTuple_String_QVal_QVal_Bool_end;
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
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end_TYPEDEF
typedef struct QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end;
#endif
#ifndef QUEST_TYPE_QOption_modeOut_modeValue_modeVar_DEFINED
#define QUEST_TYPE_QOption_modeOut_modeValue_modeVar_DEFINED
struct QOption_modeOut_modeValue_modeVar {
    int64_t tag;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_Int_Int_DEFINED
#define QUEST_TYPE_QTuple_String_Int_Int_DEFINED
struct QTuple_String_Int_Int {
    QString * _0;
    QInt _1;
    QInt _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QVal_DEFINED
#define QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QVal_DEFINED
struct QTuple_QTuple_String_Int_Int_end_QVal {
    QTuple_String_Int_Int * _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_DEFINED
#define QUEST_TYPE_QTuple_Int_String_QVal_DEFINED
struct QTuple_Int_String_QVal {
    QInt _0;
    QString * _1;
    QVal _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_Q_fd5a88cf27b6eb4d_DEFINED
#define QUEST_TYPE_QTuple_Int_String_QVal_Q_fd5a88cf27b6eb4d_DEFINED
struct QTuple_Int_String_QVal_Q_fd5a88cf27b6eb4d {
    QInt _0;
    QString * _1;
    QVal _2;
    QOption_modeOut_modeValue_modeVar * _3;
    QBoolSlot _4;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end_DEFINED
#define QUEST_TYPE_QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end_DEFINED
struct QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end {
    QInt _0;
    QVal _1;
    QVal _2;
    QOption_modeOut_modeValue_modeVar * _3;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_Bool_DEFINED
#define QUEST_TYPE_QTuple_Int_String_QVal_Bool_DEFINED
struct QTuple_Int_String_QVal_Bool {
    QInt _0;
    QString * _1;
    QVal _2;
    QBoolSlot _3;
};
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
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_String_QVal_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_Int_String_QVal_end_DEFINED
struct QTuple_QTuple_Int_String_QVal_end {
    QTuple_Int_String_QVal * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end_DEFINED
struct QTuple_QTuple_Int_String_QVal_QVal_QVal_Bool_Bool_end {
    QTuple_Int_String_QVal_QVal_QVal_Bool_Bool * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_DEFINED
#define QUEST_TYPE_QTuple_Int_QVal_DEFINED
struct QTuple_Int_QVal {
    QInt _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1_DEFINED
#define QUEST_TYPE_QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1_DEFINED
struct QTuple_QTuple_Int_QVal_Q_3dc52e530dd3b9e1 {
    QTuple_Int_QVal_QVal_QOption_modeOut_modeValue_modeVar_end * _0;
};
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
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_DEFINED
#define QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_DEFINED
struct Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 {
    QTuple_String_Int_Int * _0;
    Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4 * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_9d01f59cb270e31c_DEFINED
struct RecGroup0_0_QTuple_Strin_9d01f59cb270e31c {
    QString * _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_DEFINED
#define QUEST_TYPE_QTuple_String_DEFINED
struct QTuple_String {
    QString * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_String_DEFINED
#define QUEST_TYPE_QTuple_String_String_DEFINED
struct QTuple_String_String {
    QString * _0;
    QString * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_d76052ac4845c382_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_d76052ac4845c382_DEFINED
struct RecGroup0_0_QTuple_Self1_d76052ac4845c382 {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__6296130457467eeb_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__6296130457467eeb_DEFINED
struct RecGroup0_0_QTuple_QVal__6296130457467eeb {
    QVal _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_677fd9955907c104_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_677fd9955907c104_DEFINED
struct RecGroup0_0_QTuple_Self1_677fd9955907c104 {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_9fa51444ab435999_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_9fa51444ab435999_DEFINED
struct RecGroup0_0_QTuple_Self1_9fa51444ab435999 {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__49536c8a5b3334ae_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__49536c8a5b3334ae_DEFINED
struct RecGroup0_0_QTuple_QVal__49536c8a5b3334ae {
    QVal _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    QVal _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7_DEFINED
struct RecGroup0_0_QTuple_QVal__62f7bdc90afd8ed7 {
    QVal _0;
    QVal _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917_DEFINED
struct RecGroup0_0_QTuple_Self1_0f3bd7cc576c9917 {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
    QString * _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__512028a68c9e3086_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__512028a68c9e3086_DEFINED
struct RecGroup0_0_QTuple_QVal__512028a68c9e3086 {
    QVal _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_QVal_DEFINED
#define QUEST_TYPE_QTuple_QVal_DEFINED
struct QTuple_QVal {
    QVal _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f_DEFINED
struct RecGroup0_0_QTuple_Strin_c9f96b844e52fd7f {
    QString * _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b_DEFINED
struct RecGroup0_0_QTuple_QVal__e401ce0b0b096e1b {
    QVal _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1_DEFINED
struct RecGroup0_0_QTuple_QVal__5329b8ba97de6cc1 {
    QVal _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__071ada0d0f71da3b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__071ada0d0f71da3b_DEFINED
struct RecGroup0_0_QTuple_QVal__071ada0d0f71da3b {
    QVal _0;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_2be6d72c360a809a_DEFINED
struct RecGroup0_0_QTuple_Int_S_2be6d72c360a809a {
    QInt _0;
    QString * _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_9f007d791653f8a0_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_9f007d791653f8a0_DEFINED
struct RecGroup0_0_QTuple_Int_S_9f007d791653f8a0 {
    QInt _0;
    QString * _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
    QOption_modeOut_modeValue_modeVar * _3;
    QBoolSlot _4;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_0fb8912496805194_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_0fb8912496805194_DEFINED
struct RecGroup0_0_QTuple_Int_Q_0fb8912496805194 {
    QInt _0;
    QVal _1;
    QVal _2;
    QOption_modeOut_modeValue_modeVar * _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_9ff9585dd701e1ca_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_9ff9585dd701e1ca_DEFINED
struct RecGroup0_0_QTuple_Int_S_9ff9585dd701e1ca {
    QInt _0;
    QString * _1;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _2;
    QBoolSlot _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_c4b22a6b568453f2_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_c4b22a6b568453f2_DEFINED
struct RecGroup0_0_QTuple_Int_S_c4b22a6b568453f2 {
    QInt _0;
    QString * _1;
    QVal _2;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a_DEFINED
struct RecGroup0_0_QTuple_QTupl_96ec97a89d856d9a {
    RecGroup0_0_QTuple_Int_S_2be6d72c360a809a * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_d00a7583d32d9357_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_d00a7583d32d9357_DEFINED
struct RecGroup0_0_QTuple_Self2_d00a7583d32d9357 {
    RecGroup0_0_QTuple_Int_S_2be6d72c360a809a * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75_DEFINED
struct RecGroup0_0_QTuple_Self2_ae4a3e8f23e82f75 {
    RecGroup0_0_QTuple_Int_S_56c0b1530a080c74 * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23_DEFINED
struct RecGroup0_0_QTuple_Int_Q_14744dffc3b82b23 {
    QInt _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6_DEFINED
struct RecGroup0_0_QTuple_Self2_b196bcbf619d9ab6 {
    RecGroup0_0_QTuple_Int_Q_0fb8912496805194 * _0;
};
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
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QVal_QOption_modeOut_modeValue_modeVar_end_DEFINED
#define QUEST_TYPE_QTuple_Int_String_QVal_QOption_modeOut_modeValue_modeVar_end_DEFINED
struct QTuple_Int_String_QVal_QOption_modeOut_modeValue_modeVar_end {
    QInt _0;
    QString * _1;
    QVal _2;
    QOption_modeOut_modeValue_modeVar * _3;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_QVal_DEFINED
#define QUEST_TYPE_QTuple_String_QVal_DEFINED
struct QTuple_String_QVal {
    QString * _0;
    QVal _1;
};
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
#endif
#ifndef QUEST_TYPE_QTuple_QVal_QVal_DEFINED
#define QUEST_TYPE_QTuple_QVal_QVal_DEFINED
struct QTuple_QVal_QVal {
    QVal _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_QVal_QVal_Bool_DEFINED
#define QUEST_TYPE_QTuple_Int_QVal_QVal_QVal_Bool_DEFINED
struct QTuple_Int_QVal_QVal_QVal_Bool {
    QInt _0;
    QVal _1;
    QVal _2;
    QVal _3;
    QBoolSlot _4;
};
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_QVal_QVal_QVal_Bool_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_Int_QVal_QVal_QVal_Bool_end_DEFINED
struct QTuple_QTuple_Int_QVal_QVal_QVal_Bool_end {
    QTuple_Int_QVal_QVal_QVal_Bool * _0;
};
#endif
#ifndef QUEST_TYPE_QOption_fieldDecl_QTuple_b40d011788869715_DEFINED
#define QUEST_TYPE_QOption_fieldDecl_QTuple_b40d011788869715_DEFINED
struct QOption_fieldDecl_QTuple_b40d011788869715 {
    int64_t tag;
    union {
        struct QOption_fieldDecl_QTuple_b40d011788869715_fieldDecl_payload {
            QVal _0;
        } qo_fieldDecl;
        struct QOption_fieldDecl_QTuple_b40d011788869715_fieldGroup_payload {
            QInt _0;
            QVal _1;
        } qo_fieldGroup;
        struct QOption_fieldDecl_QTuple_b40d011788869715_fieldVal_payload {
            QTuple_Int_QVal_QVal_QVal_Bool * _0;
        } qo_fieldVal;
    } u;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_QVal_QVal_QVal_DEFINED
#define QUEST_TYPE_QTuple_Int_QVal_QVal_QVal_QVal_DEFINED
struct QTuple_Int_QVal_QVal_QVal_QVal {
    QInt _0;
    QVal _1;
    QVal _2;
    QVal _3;
    QVal _4;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_Rec0_QTuple_Q_d966f6aadf76a6f0_DEFINED
#define QUEST_TYPE_QTuple_Int_Rec0_QTuple_Q_d966f6aadf76a6f0_DEFINED
struct QTuple_Int_Rec0_QTuple_Q_d966f6aadf76a6f0 {
    QInt _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    QVal _2;
    QVal _3;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_DEFINED
#define QUEST_TYPE_QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_DEFINED
struct QTuple_String_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end {
    QString * _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
};
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_DEFINED
#define QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_DEFINED
struct Rec0_QTuple_QTuple_String_Int_dd06083f992c650d {
    QTuple_String_Int_Int * _0;
    Rec0_QOption_declDefKind_QTup_631f86f008a9003a * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_d1191cfcc526293b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_d1191cfcc526293b_DEFINED
struct RecGroup0_0_QTuple_Self1_d1191cfcc526293b {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_QVal_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_QVal_end_DEFINED
struct QTuple_QTuple_QVal_end {
    QTuple_QVal * _0;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__2d869a01dca091c3_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__2d869a01dca091c3_DEFINED
struct RecGroup0_0_QTuple_QVal__2d869a01dca091c3 {
    QVal _0;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_8a5c74d05406195a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_8a5c74d05406195a_DEFINED
struct RecGroup0_0_QTuple_Self1_8a5c74d05406195a {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__d48a230e291ac236_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__d48a230e291ac236_DEFINED
struct RecGroup0_0_QTuple_QVal__d48a230e291ac236 {
    QVal _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_853cee0c344c1d26_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_853cee0c344c1d26_DEFINED
struct RecGroup0_0_QTuple_Self1_853cee0c344c1d26 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e_DEFINED
struct RecGroup0_0_QTuple_Rec0__a157a61e0e9ab07e {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
    QVal _2;
    QVal _3;
};
#endif
#ifndef QUEST_TYPE_QTuple_Bool_DEFINED
#define QUEST_TYPE_QTuple_Bool_DEFINED
struct QTuple_Bool {
    QBoolSlot _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_acc289753a09619d_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_acc289753a09619d_DEFINED
struct RecGroup0_0_QTuple_Self1_acc289753a09619d {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QVal _1;
    QVal _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_Char_String_DEFINED
#define QUEST_TYPE_QTuple_Char_String_DEFINED
struct QTuple_Char_String {
    QCharSlot _0;
    QString * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148_DEFINED
struct RecGroup0_0_QTuple_Self1_89ea5e1ffcb87148 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f_DEFINED
struct RecGroup0_0_QTuple_QVal__fba7b2cdecf8e62f {
    QVal _0;
    QVal _1;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _2;
    QVal _3;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc_DEFINED
struct RecGroup0_0_QTuple_Self1_bfaf41e66c0669fc {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c_DEFINED
struct RecGroup0_0_QTuple_Self1_1ba7e35633b75d4c {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1f46030b08063a3b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1f46030b08063a3b_DEFINED
struct RecGroup0_0_QTuple_Self1_1f46030b08063a3b {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QString * _1;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d_DEFINED
struct RecGroup0_0_QTuple_Self1_11e1197c4eba3e3d {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QVal _1;
    QVal _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_DEFINED
#define QUEST_TYPE_QTuple_Int_String_DEFINED
struct QTuple_Int_String {
    QInt _0;
    QString * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_413313c0449e9fe5_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_413313c0449e9fe5_DEFINED
struct RecGroup0_0_QTuple_Self1_413313c0449e9fe5 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__ad8557cddf17a48a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__ad8557cddf17a48a_DEFINED
struct RecGroup0_0_QTuple_QVal__ad8557cddf17a48a {
    QVal _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    QVal _2;
    QVal _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_6246b784daeb3c0b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_6246b784daeb3c0b_DEFINED
struct RecGroup0_0_QTuple_Self1_6246b784daeb3c0b {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QVal _1;
    QVal _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_Real_String_DEFINED
#define QUEST_TYPE_QTuple_Real_String_DEFINED
struct QTuple_Real_String {
    QReal _0;
    QString * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__9a786fa8f6027db2_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__9a786fa8f6027db2_DEFINED
struct RecGroup0_0_QTuple_QVal__9a786fa8f6027db2 {
    QVal _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_95c9747fe52645e5_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_95c9747fe52645e5_DEFINED
struct RecGroup0_0_QTuple_Self1_95c9747fe52645e5 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QString * _1;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__42d4444a96da9a54_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__42d4444a96da9a54_DEFINED
struct RecGroup0_0_QTuple_QVal__42d4444a96da9a54 {
    QVal _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1e8ce851703cfee4_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1e8ce851703cfee4_DEFINED
struct RecGroup0_0_QTuple_Self1_1e8ce851703cfee4 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43_DEFINED
struct RecGroup0_0_QTuple_Strin_bbdcadb7ae32ad43 {
    QString * _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    QBoolSlot _2;
    QVal _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_5baaab61018a4495_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_5baaab61018a4495_DEFINED
struct RecGroup0_0_QTuple_Self1_5baaab61018a4495 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    QString * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_cb7901211af9ed1d_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_cb7901211af9ed1d_DEFINED
struct RecGroup0_0_QTuple_Self1_cb7901211af9ed1d {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
};
#endif
#ifndef QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_DEFINED
#define QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end_DEFINED
struct QTuple_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_end {
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _0;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_7849cbf59e1a1ce1_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_7849cbf59e1a1ce1_DEFINED
struct RecGroup0_0_QTuple_Self1_7849cbf59e1a1ce1 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_6b5a4f68bf113776_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_6b5a4f68bf113776_DEFINED
struct RecGroup0_0_QTuple_Int_Q_6b5a4f68bf113776 {
    QInt _0;
    QVal _1;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _2;
    QVal _3;
    QBoolSlot _4;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_bbeebf7d40891818_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_bbeebf7d40891818_DEFINED
struct RecGroup0_0_QTuple_Self1_bbeebf7d40891818 {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_f002cffd35a8d89e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_f002cffd35a8d89e_DEFINED
struct RecGroup0_0_QTuple_Int_Q_f002cffd35a8d89e {
    QInt _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_92d8448b89bea116_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_92d8448b89bea116_DEFINED
struct RecGroup0_0_QTuple_Self2_92d8448b89bea116 {
    RecGroup0_0_QTuple_Int_Q_6b5a4f68bf113776 * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_fiel_c3a1563261864742_DEFINED
#define QUEST_TYPE_RecGroup0_0_QOption_fiel_c3a1563261864742_DEFINED
struct RecGroup0_0_QOption_fiel_c3a1563261864742 {
    int64_t tag;
    union {
        struct RecGroup0_0_QOption_fiel_c3a1563261864742_fieldDecl_payload {
            Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
        } qo_fieldDecl;
        struct RecGroup0_0_QOption_fiel_c3a1563261864742_fieldGroup_payload {
            QInt _0;
            QVal _1;
        } qo_fieldGroup;
        struct RecGroup0_0_QOption_fiel_c3a1563261864742_fieldVal_payload {
            RecGroup0_0_QTuple_Int_Q_6b5a4f68bf113776 * _0;
        } qo_fieldVal;
    } u;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_a9964472c4144d18_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_a9964472c4144d18_DEFINED
struct RecGroup0_0_QTuple_Int_S_a9964472c4144d18 {
    QInt _0;
    QString * _1;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _2;
    QBoolSlot _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_e427e045ae44537b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_e427e045ae44537b_DEFINED
struct RecGroup0_0_QTuple_Int_Q_e427e045ae44537b {
    QInt _0;
    QVal _1;
    QVal _2;
    QVal _3;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _4;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_R_15c4413b6137612b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_R_15c4413b6137612b_DEFINED
struct RecGroup0_0_QTuple_Int_R_15c4413b6137612b {
    QInt _0;
    Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * _1;
    QVal _2;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_03773ee8d28de7d7_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_03773ee8d28de7d7_DEFINED
struct RecGroup0_0_QTuple_Int_S_03773ee8d28de7d7 {
    QInt _0;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _1;
    QVal _2;
    QVal _3;
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _4;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_QVal_QVal_Bool_DEFINED
#define QUEST_TYPE_QTuple_String_QVal_QVal_Bool_DEFINED
struct QTuple_String_QVal_QVal_Bool {
    QString * _0;
    QVal _1;
    QVal _2;
    QBoolSlot _3;
};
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
#endif
#ifndef QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end_DEFINED
#define QUEST_TYPE_QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end_DEFINED
struct QTuple_Rec0_QTuple_QTuple_String_Int_dd06083f992c650d_end {
    Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_QVal_QVal_Bool_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_String_QVal_QVal_Bool_end_DEFINED
struct QTuple_QTuple_String_QVal_QVal_Bool_end {
    QTuple_String_QVal_QVal_Bool * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_String_QVal_QVal_Bool_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_String_String_QVal_QVal_Bool_end_DEFINED
struct QTuple_QTuple_String_String_QVal_QVal_Bool_end {
    QTuple_String_String_QVal_QVal_Bool * _0;
};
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
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_5915604074019bd9_DEFINED
#define QUEST_TYPE_QTuple_QTuple_String_Int_5915604074019bd9_DEFINED
struct QTuple_QTuple_String_Int_5915604074019bd9 {
    QTuple_String_Int_Int * _0;
    QOption_phraseDecl_QTupl_64c7a4f990d790c7 * _1;
};
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end_DEFINED
#define QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end_DEFINED
struct QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end {
    QTuple_String_Int_Int * _0;
    QTuple_QVal * _1;
};
#endif
typedef QOption_modeOut_modeValue_modeVar * quest_type_questlang__syntax__Ast_ParamMode;
typedef QVal quest_type_questlang__syntax__Ast_Node;
typedef QVal quest_type_questlang__syntax__Ast_TypeFormalOf;
typedef QVal quest_type_questlang__syntax__Ast_QuantifierOf;
typedef QVal quest_type_questlang__syntax__Ast_FieldSigOf;
typedef QVal quest_type_questlang__syntax__Ast_RecordFieldSigOf;
typedef QVal quest_type_questlang__syntax__Ast_VariantFieldSigOf;
typedef QVal quest_type_questlang__syntax__Ast_TypeBindingOf;
typedef QVal quest_type_questlang__syntax__Ast_SignatureOf;
typedef QVal quest_type_questlang__syntax__Ast_OptionFieldSigOf;
typedef Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * quest_type_questlang__syntax__Ast_TypeExpr;
typedef Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * quest_type_questlang__syntax__Ast_KindExpr;
typedef RecGroup0_0_QTuple_Int_S_2be6d72c360a809a * quest_type_questlang__syntax__Ast_TypeFormal;
typedef RecGroup0_0_QTuple_Int_S_9f007d791653f8a0 * quest_type_questlang__syntax__Ast_Quantifier;
typedef RecGroup0_0_QTuple_Int_Q_0fb8912496805194 * quest_type_questlang__syntax__Ast_FieldSig;
typedef RecGroup0_0_QTuple_Int_S_9ff9585dd701e1ca * quest_type_questlang__syntax__Ast_RecordFieldSig;
typedef RecGroup0_0_QTuple_Int_S_c4b22a6b568453f2 * quest_type_questlang__syntax__Ast_OptionFieldSig;
typedef RecGroup0_0_QTuple_Int_S_9ff9585dd701e1ca * quest_type_questlang__syntax__Ast_VariantFieldSig;
typedef RecGroup0_0_QTuple_Int_S_56c0b1530a080c74 * quest_type_questlang__syntax__Ast_TypeBinding;
typedef RecGroup0_0_QOption_sigK_4e244b417c5c4821 * quest_type_questlang__syntax__Ast_Signature;
typedef QTuple_Int_String_QVal_QOption_modeOut_modeValue_modeVar_end * quest_type_questlang__syntax__Ast_FormalParam;
typedef QTuple_String_QVal * quest_type_questlang__syntax__Ast_InspectBinder;
typedef QTuple_Int_QVal_String_QVal_QVal * quest_type_questlang__syntax__Ast_ImportItem;
typedef QTuple_QVal * quest_type_questlang__syntax__Ast_ImportPhrase;
typedef QVal quest_type_questlang__syntax__Ast_ElsifBranchOf;
typedef QVal quest_type_questlang__syntax__Ast_TupleFieldBindingOf;
typedef QVal quest_type_questlang__syntax__Ast_TupleFieldOf;
typedef QVal quest_type_questlang__syntax__Ast_RecordBindingOf;
typedef QVal quest_type_questlang__syntax__Ast_CaseBranchOf;
typedef QVal quest_type_questlang__syntax__Ast_InspectBranchOf;
typedef QVal quest_type_questlang__syntax__Ast_TryBranchOf;
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * quest_type_questlang__syntax__Ast_Expr;
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * quest_type_questlang__syntax__Ast_Decl;
typedef RecGroup0_0_QTuple_Self1_7849cbf59e1a1ce1 * quest_type_questlang__syntax__Ast_ElsifBranch;
typedef RecGroup0_0_QTuple_Int_Q_6b5a4f68bf113776 * quest_type_questlang__syntax__Ast_TupleFieldBinding;
typedef RecGroup0_0_QOption_fiel_c3a1563261864742 * quest_type_questlang__syntax__Ast_TupleField;
typedef RecGroup0_0_QTuple_Int_S_a9964472c4144d18 * quest_type_questlang__syntax__Ast_RecordBinding;
typedef RecGroup0_0_QTuple_Int_Q_e427e045ae44537b * quest_type_questlang__syntax__Ast_CaseBranch;
typedef RecGroup0_0_QTuple_Int_R_15c4413b6137612b * quest_type_questlang__syntax__Ast_InspectBranch;
typedef RecGroup0_0_QTuple_Int_S_03773ee8d28de7d7 * quest_type_questlang__syntax__Ast_TryBranch;
typedef QTuple_String_QVal_QVal_Bool * quest_type_questlang__syntax__Ast_InterfaceDecl;
typedef QTuple_String_String_QVal_QVal_Bool * quest_type_questlang__syntax__Ast_ModuleDecl;
typedef QOption_phraseDecl_QTupl_64c7a4f990d790c7 * quest_type_questlang__syntax__Ast_PhraseForm;
typedef QTuple_QTuple_String_Int_5915604074019bd9 * quest_type_questlang__syntax__Ast_Phrase;
typedef QTuple_QVal * quest_type_questlang__syntax__Ast_ProgramForm;
typedef QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end * quest_type_questlang__syntax__Ast_Program;
typedef Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * (*quest_sig_questlang__syntax__Ast_makeType)(QTuple_String_Int_Int * span, Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4 * form);
typedef Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * (*quest_sig_questlang__syntax__Ast_makeKind)(QTuple_String_Int_Int * span, Rec0_QOption_kindAll_QTuple_S_780dca736dfc2ff4 * form);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_makeExpr)(QTuple_String_Int_Int * span, Rec0_QOption_declDefKind_QTup_631f86f008a9003a * form);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_makeDecl)(QTuple_String_Int_Int * span, Rec0_QOption_declDefKind_QTup_631f86f008a9003a * form);
typedef QTuple_QTuple_String_Int_5915604074019bd9 * (*quest_sig_questlang__syntax__Ast_makePhrase)(QTuple_String_Int_Int * span, QOption_phraseDecl_QTupl_64c7a4f990d790c7 * form);
typedef QTuple_QTuple_String_Int_Int_end_QTuple_QVal_end * (*quest_sig_questlang__syntax__Ast_makeProgram)(QTuple_String_Int_Int * span, QVal phrases);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_exprInt)(QTuple_String_Int_Int * span, QInt value, QString * lexeme);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_exprReal)(QTuple_String_Int_Int * span, QReal value, QString * lexeme);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_exprChar)(QTuple_String_Int_Int * span, QChar value, QString * lexeme);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_exprString)(QTuple_String_Int_Int * span, QString * value, QString * lexeme);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_exprBool)(QTuple_String_Int_Int * span, QBool value);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_exprOk)(QTuple_String_Int_Int * span);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_exprId)(QTuple_String_Int_Int * span, QString * name);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_exprInfix)(QTuple_String_Int_Int * span, Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * left, QString * op, Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * right);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_exprApp)(QTuple_String_Int_Int * span, Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * func, QVal args);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_exprSelect)(QTuple_String_Int_Int * span, Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * target, QString * field);
typedef Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * (*quest_sig_questlang__syntax__Ast_typePath)(QTuple_String_Int_Int * span, QVal path);
typedef Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * (*quest_sig_questlang__syntax__Ast_typePathSimple)(QTuple_String_Int_Int * span, QString * name);
typedef Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * (*quest_sig_questlang__syntax__Ast_typeTuple)(QTuple_String_Int_Int * span, QVal fields);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_declLetVal)(QTuple_String_Int_Int * span, QString * name, Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * value, QVal typeAnnot);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_declTypeBinding)(QTuple_String_Int_Int * span, QString * name, Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 * typeVal, QBool isDef);
typedef Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * (*quest_sig_questlang__syntax__Ast_declExprStmt)(QTuple_String_Int_Int * span, Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * expr);
typedef QTuple_Int_String_QVal_QOption_modeOut_modeValue_modeVar_end * (*quest_sig_questlang__syntax__Ast_formalParam)(QInt offset, QString * name, QVal typeAnnot, QOption_modeOut_modeValue_modeVar * mode);
typedef RecGroup0_0_QTuple_Int_Q_0fb8912496805194 * (*quest_sig_questlang__syntax__Ast_fieldSig)(QInt offset, QVal name, QVal typeSig, QOption_modeOut_modeValue_modeVar * mode);
typedef RecGroup0_0_QTuple_Int_Q_6b5a4f68bf113776 * (*quest_sig_questlang__syntax__Ast_tupleBinding)(QInt offset, QVal name, Rec0_QTuple_QTuple_String_Int_dd06083f992c650d * value, QVal typeAnnot, QBool isVar);
typedef QTuple_Int_QVal_String_QVal_QVal * (*quest_sig_questlang__syntax__Ast_importItem)(QInt offset, QVal names, QString * interfaceName, QVal modulePaths, QVal interfacePath);
#ifdef __cplusplus
}
#endif
#endif
