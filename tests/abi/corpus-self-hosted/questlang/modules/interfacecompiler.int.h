#ifndef QUEST_INTF_QUESTLANG__MODULES__INTERFACECOMPILER_H
#define QUEST_INTF_QUESTLANG__MODULES__INTERFACECOMPILER_H
#include "quest_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "questlang/common/location.int.h"
#include "questlang/syntax/ast.int.h"
#include "questlang/types/model.int.h"
#include "questlang/types/symbols.int.h"
#include "questlang/types/env.int.h"
#include "questlang/modules/paths.int.h"
#include "questlang/modules/graph.int.h"
#include "questlang/modules/manifest.int.h"
#include "util/maybe.int.h"
#ifndef QUEST_TYPE_QTuple_String_Int_Int_TYPEDEF
#define QUEST_TYPE_QTuple_String_Int_Int_TYPEDEF
typedef struct QTuple_String_Int_Int QTuple_String_Int_Int;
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
#ifndef QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_TYPEDEF
#define QUEST_TYPE_Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280_TYPEDEF
typedef struct Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280 Rec0_QTuple_QTuple_String_Int_f591fb7dcee73280;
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
#ifndef QUEST_TYPE_QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int_TYPEDEF
#define QUEST_TYPE_QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int_TYPEDEF
typedef struct QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int;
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
#ifndef QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_String_Int_Int_end_QVal_TYPEDEF
typedef struct QTuple_QTuple_String_Int_Int_end_QVal QTuple_QTuple_String_Int_Int_end_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_String_QVal_QVal_Bool_TYPEDEF
#define QUEST_TYPE_QTuple_String_QVal_QVal_Bool_TYPEDEF
typedef struct QTuple_String_QVal_QVal_Bool QTuple_String_QVal_QVal_Bool;
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal_TYPEDEF
#define QUEST_TYPE_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal_TYPEDEF
typedef struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_QVa_e81f1644ad776238_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_String_QVa_e81f1644ad776238_TYPEDEF
typedef struct QTuple_QTuple_String_QVa_e81f1644ad776238 QTuple_QTuple_String_QVa_e81f1644ad776238;
#endif
#ifndef QUEST_TYPE_QTuple_Int_QVal_String_QVal_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_Int_QVal_String_QVal_QVal_TYPEDEF
typedef struct QTuple_Int_QVal_String_QVal_QVal QTuple_Int_QVal_String_QVal_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_String_String_QVal_String_QArray_String_TYPEDEF
#define QUEST_TYPE_QTuple_String_String_QVal_String_QArray_String_TYPEDEF
typedef struct QTuple_String_String_QVal_String_QArray_String QTuple_String_String_QVal_String_QArray_String;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_483bc82e07ff306c_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_483bc82e07ff306c_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_483bc82e07ff306c RecGroup0_0_QTuple_Strin_483bc82e07ff306c;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d;
#endif
#ifndef QUEST_TYPE_QTuple_String_Int_TYPEDEF
#define QUEST_TYPE_QTuple_String_Int_TYPEDEF
typedef struct QTuple_String_Int QTuple_String_Int;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_kind_5404ddb6c01acca4_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QOption_kind_5404ddb6c01acca4_TYPEDEF
typedef struct RecGroup0_0_QOption_kind_5404ddb6c01acca4 RecGroup0_0_QOption_kind_5404ddb6c01acca4;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_194f294b44f1322f_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_194f294b44f1322f_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_194f294b44f1322f RecGroup0_0_QTuple_Strin_194f294b44f1322f;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_52d4a987f1a49725_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_52d4a987f1a49725_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_52d4a987f1a49725 RecGroup0_0_QTuple_Strin_52d4a987f1a49725;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9 RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_8fcb1094f58faf54_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_8fcb1094f58faf54_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self2_8fcb1094f58faf54 RecGroup0_0_QTuple_Self2_8fcb1094f58faf54;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_c5f45c993819c661_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_c5f45c993819c661_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self2_c5f45c993819c661 RecGroup0_0_QTuple_Self2_c5f45c993819c661;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_701bb4382ecd036e_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_701bb4382ecd036e_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_701bb4382ecd036e RecGroup0_0_QTuple_Strin_701bb4382ecd036e;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_44826dd1448b0684_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_44826dd1448b0684_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_44826dd1448b0684 RecGroup0_0_QTuple_Strin_44826dd1448b0684;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_3b978c5cdd954e30_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_3b978c5cdd954e30_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self2_3b978c5cdd954e30 RecGroup0_0_QTuple_Self2_3b978c5cdd954e30;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_7e6c6e26396f582e_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_7e6c6e26396f582e_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_7e6c6e26396f582e RecGroup0_0_QTuple_Strin_7e6c6e26396f582e;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73 RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30_TYPEDEF
typedef struct RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30 RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3 RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_3e526ed08e667f25_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_3e526ed08e667f25_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_3e526ed08e667f25 RecGroup0_0_QTuple_Strin_3e526ed08e667f25;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_8fa9737dd5face61_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_8fa9737dd5face61_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_8fa9737dd5face61 RecGroup0_0_QTuple_QArra_8fa9737dd5face61;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_13da4434cc3d7950_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_13da4434cc3d7950_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_13da4434cc3d7950 RecGroup0_0_QTuple_Strin_13da4434cc3d7950;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_ab137605dc72ed05_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_ab137605dc72ed05_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_ab137605dc72ed05 RecGroup0_0_QTuple_Strin_ab137605dc72ed05;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_8d79da5444c415a9_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_8d79da5444c415a9_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_8d79da5444c415a9 RecGroup0_0_QTuple_Strin_8d79da5444c415a9;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_0bf905da734c84fe_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_0bf905da734c84fe_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_0bf905da734c84fe RecGroup0_0_QTuple_QArra_0bf905da734c84fe;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__0909b0b2decf3db9_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__0909b0b2decf3db9_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__0909b0b2decf3db9 RecGroup0_0_QTuple_QVal__0909b0b2decf3db9;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_edbf69e0a6017bff_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_edbf69e0a6017bff_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_edbf69e0a6017bff RecGroup0_0_QTuple_Strin_edbf69e0a6017bff;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_tupl_05259466b555c52e_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QOption_tupl_05259466b555c52e_TYPEDEF
typedef struct RecGroup0_0_QOption_tupl_05259466b555c52e RecGroup0_0_QOption_tupl_05259466b555c52e;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_9e5a10d76b597163_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_9e5a10d76b597163_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_9e5a10d76b597163 RecGroup0_0_QTuple_QArra_9e5a10d76b597163;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_9090d707cc236f33_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_9090d707cc236f33_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_9090d707cc236f33 RecGroup0_0_QTuple_Strin_9090d707cc236f33;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_0b526577c1ff0fea_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_0b526577c1ff0fea_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_0b526577c1ff0fea RecGroup0_0_QTuple_QArra_0b526577c1ff0fea;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_TYPEDEF
typedef struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5 RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874;
#endif
#ifndef QUEST_TYPE_QTuple_String_String_String_TYPEDEF
#define QUEST_TYPE_QTuple_String_String_String_TYPEDEF
typedef struct QTuple_String_String_String QTuple_String_String_String;
#endif
#ifndef QUEST_TYPE_QOption_interfaceUnit_moduleUnit_programUnit_TYPEDEF
#define QUEST_TYPE_QOption_interfaceUnit_moduleUnit_programUnit_TYPEDEF
typedef struct QOption_interfaceUnit_moduleUnit_programUnit QOption_interfaceUnit_moduleUnit_programUnit;
#endif
#ifndef QUEST_TYPE_QTuple_QArray_String_QVal_String_TYPEDEF
#define QUEST_TYPE_QTuple_QArray_String_QVal_String_TYPEDEF
typedef struct QTuple_QArray_String_QVal_String QTuple_QArray_String_QVal_String;
#endif
#ifndef QUEST_TYPE_QTuple_QOption_interface_d389162375b8ce53_TYPEDEF
#define QUEST_TYPE_QTuple_QOption_interface_d389162375b8ce53_TYPEDEF
typedef struct QTuple_QOption_interface_d389162375b8ce53 QTuple_QOption_interface_d389162375b8ce53;
#endif
#ifndef QUEST_TYPE_QTuple_String_String_Real_String_String_TYPEDEF
#define QUEST_TYPE_QTuple_String_String_Real_String_String_TYPEDEF
typedef struct QTuple_String_String_Real_String_String QTuple_String_String_Real_String_String;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_QVal_end_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_QVal_end_QVal_TYPEDEF
typedef struct QTuple_QTuple_QVal_end_QVal QTuple_QTuple_QVal_end_QVal;
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45_TYPEDEF
#define QUEST_TYPE_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45_TYPEDEF
typedef struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45 Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45;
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
#ifndef QUEST_TYPE_QTuple_String_DEFINED
#define QUEST_TYPE_QTuple_String_DEFINED
struct QTuple_String {
    QString * _0;
};
static_assert(offsetof(struct QTuple_String, _0) == 0, layout_QTuple_String__0);
static_assert(sizeof(struct QTuple_String) == 8, layout_QTuple_String_size);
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
#ifndef QUEST_TYPE_QTuple_QVal_DEFINED
#define QUEST_TYPE_QTuple_QVal_DEFINED
struct QTuple_QVal {
    QVal _0;
};
static_assert(offsetof(struct QTuple_QVal, _0) == 0, layout_QTuple_QVal__0);
static_assert(sizeof(struct QTuple_QVal) == 8, layout_QTuple_QVal_size);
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
#ifndef QUEST_TYPE_QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int_DEFINED
#define QUEST_TYPE_QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int_DEFINED
struct QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int {
    RecGroup0_0_QOption_sigK_4e244b417c5c4821 * _0;
    QInt _1;
};
static_assert(offsetof(struct QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int, _0) == 0, layout_QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int__0);
static_assert(offsetof(struct QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int, _1) == 8, layout_QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int__1);
static_assert(sizeof(struct QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int) == 16, layout_QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int_size);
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
#ifndef QUEST_TYPE_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal_DEFINED
#define QUEST_TYPE_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal_DEFINED
struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal {
    QVal _0;
    QString * _1;
    QVal _2;
    QBoolSlot _3;
    QVal _4;
    QVal _5;
    QVal _6;
    QVal _7;
    QVal _8;
    QVal _9;
};
static_assert(offsetof(struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal, _0) == 0, layout_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal__0);
static_assert(offsetof(struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal, _1) == 8, layout_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal__1);
static_assert(offsetof(struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal, _2) == 16, layout_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal__2);
static_assert(offsetof(struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal, _3) == 24, layout_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal__3);
static_assert(offsetof(struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal, _4) == 32, layout_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal__4);
static_assert(offsetof(struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal, _5) == 40, layout_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal__5);
static_assert(offsetof(struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal, _6) == 48, layout_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal__6);
static_assert(offsetof(struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal, _7) == 56, layout_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal__7);
static_assert(offsetof(struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal, _8) == 64, layout_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal__8);
static_assert(offsetof(struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal, _9) == 72, layout_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal__9);
static_assert(sizeof(struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal) == 80, layout_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal_size);
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_String_QVa_e81f1644ad776238_DEFINED
#define QUEST_TYPE_QTuple_QTuple_String_QVa_e81f1644ad776238_DEFINED
struct QTuple_QTuple_String_QVa_e81f1644ad776238 {
    QTuple_String_QVal_QVal_Bool * _0;
    Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal * _1;
    QString * _2;
    QVal _3;
    QString * _4;
    QArray * _5;
};
static_assert(offsetof(struct QTuple_QTuple_String_QVa_e81f1644ad776238, _0) == 0, layout_QTuple_QTuple_String_QVa_e81f1644ad776238__0);
static_assert(offsetof(struct QTuple_QTuple_String_QVa_e81f1644ad776238, _1) == 8, layout_QTuple_QTuple_String_QVa_e81f1644ad776238__1);
static_assert(offsetof(struct QTuple_QTuple_String_QVa_e81f1644ad776238, _2) == 16, layout_QTuple_QTuple_String_QVa_e81f1644ad776238__2);
static_assert(offsetof(struct QTuple_QTuple_String_QVa_e81f1644ad776238, _3) == 24, layout_QTuple_QTuple_String_QVa_e81f1644ad776238__3);
static_assert(offsetof(struct QTuple_QTuple_String_QVa_e81f1644ad776238, _4) == 32, layout_QTuple_QTuple_String_QVa_e81f1644ad776238__4);
static_assert(offsetof(struct QTuple_QTuple_String_QVa_e81f1644ad776238, _5) == 40, layout_QTuple_QTuple_String_QVa_e81f1644ad776238__5);
static_assert(sizeof(struct QTuple_QTuple_String_QVa_e81f1644ad776238) == 48, layout_QTuple_QTuple_String_QVa_e81f1644ad776238_size);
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
#ifndef QUEST_TYPE_QTuple_String_String_QVal_String_QArray_String_DEFINED
#define QUEST_TYPE_QTuple_String_String_QVal_String_QArray_String_DEFINED
struct QTuple_String_String_QVal_String_QArray_String {
    QString * _0;
    QString * _1;
    QVal _2;
    QString * _3;
    QArray * _4;
};
static_assert(offsetof(struct QTuple_String_String_QVal_String_QArray_String, _0) == 0, layout_QTuple_String_String_QVal_String_QArray_String__0);
static_assert(offsetof(struct QTuple_String_String_QVal_String_QArray_String, _1) == 8, layout_QTuple_String_String_QVal_String_QArray_String__1);
static_assert(offsetof(struct QTuple_String_String_QVal_String_QArray_String, _2) == 16, layout_QTuple_String_String_QVal_String_QArray_String__2);
static_assert(offsetof(struct QTuple_String_String_QVal_String_QArray_String, _3) == 24, layout_QTuple_String_String_QVal_String_QArray_String__3);
static_assert(offsetof(struct QTuple_String_String_QVal_String_QArray_String, _4) == 32, layout_QTuple_String_String_QVal_String_QArray_String__4);
static_assert(sizeof(struct QTuple_String_String_QVal_String_QArray_String) == 40, layout_QTuple_String_String_QVal_String_QArray_String_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_483bc82e07ff306c_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_483bc82e07ff306c_DEFINED
struct RecGroup0_0_QTuple_Strin_483bc82e07ff306c {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_483bc82e07ff306c, _0) == 0, layout_RecGroup0_0_QTuple_Strin_483bc82e07ff306c__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_483bc82e07ff306c, _1) == 8, layout_RecGroup0_0_QTuple_Strin_483bc82e07ff306c__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_483bc82e07ff306c, _2) == 16, layout_RecGroup0_0_QTuple_Strin_483bc82e07ff306c__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_483bc82e07ff306c, _3) == 24, layout_RecGroup0_0_QTuple_Strin_483bc82e07ff306c__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_483bc82e07ff306c) == 32, layout_RecGroup0_0_QTuple_Strin_483bc82e07ff306c_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d_DEFINED
struct RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d {
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d, _0) == 0, layout_RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d) == 8, layout_RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d_size);
#endif
#ifndef QUEST_TYPE_QTuple_String_Int_DEFINED
#define QUEST_TYPE_QTuple_String_Int_DEFINED
struct QTuple_String_Int {
    QString * _0;
    QInt _1;
};
static_assert(offsetof(struct QTuple_String_Int, _0) == 0, layout_QTuple_String_Int__0);
static_assert(offsetof(struct QTuple_String_Int, _1) == 8, layout_QTuple_String_Int__1);
static_assert(sizeof(struct QTuple_String_Int) == 16, layout_QTuple_String_Int_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_kind_5404ddb6c01acca4_DEFINED
#define QUEST_TYPE_RecGroup0_0_QOption_kind_5404ddb6c01acca4_DEFINED
struct RecGroup0_0_QOption_kind_5404ddb6c01acca4 {
    int64_t tag;
    union {
        struct RecGroup0_0_QOption_kind_5404ddb6c01acca4_kindAll_payload {
            QString * _0;
            QInt _1;
            RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
            RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _3;
        } qo_kindAll;
        struct RecGroup0_0_QOption_kind_5404ddb6c01acca4_kindPower_payload {
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
        } qo_kindPower;
        struct RecGroup0_0_QOption_kind_5404ddb6c01acca4_kindVar_payload {
            QString * _0;
            QInt _1;
        } qo_kindVar;
    } u;
};
static_assert(offsetof(struct RecGroup0_0_QOption_kind_5404ddb6c01acca4, u.qo_kindAll._0) == 8, layout_RecGroup0_0_QOption_kind_5404ddb6c01acca4_u_qo_kindAll__0);
static_assert(offsetof(struct RecGroup0_0_QOption_kind_5404ddb6c01acca4, u.qo_kindAll._1) == 16, layout_RecGroup0_0_QOption_kind_5404ddb6c01acca4_u_qo_kindAll__1);
static_assert(offsetof(struct RecGroup0_0_QOption_kind_5404ddb6c01acca4, u.qo_kindAll._2) == 24, layout_RecGroup0_0_QOption_kind_5404ddb6c01acca4_u_qo_kindAll__2);
static_assert(offsetof(struct RecGroup0_0_QOption_kind_5404ddb6c01acca4, u.qo_kindAll._3) == 32, layout_RecGroup0_0_QOption_kind_5404ddb6c01acca4_u_qo_kindAll__3);
static_assert(offsetof(struct RecGroup0_0_QOption_kind_5404ddb6c01acca4, u.qo_kindPower._0) == 8, layout_RecGroup0_0_QOption_kind_5404ddb6c01acca4_u_qo_kindPower__0);
static_assert(offsetof(struct RecGroup0_0_QOption_kind_5404ddb6c01acca4, u.qo_kindVar._0) == 8, layout_RecGroup0_0_QOption_kind_5404ddb6c01acca4_u_qo_kindVar__0);
static_assert(offsetof(struct RecGroup0_0_QOption_kind_5404ddb6c01acca4, u.qo_kindVar._1) == 16, layout_RecGroup0_0_QOption_kind_5404ddb6c01acca4_u_qo_kindVar__1);
static_assert(sizeof(struct RecGroup0_0_QOption_kind_5404ddb6c01acca4) == 40, layout_RecGroup0_0_QOption_kind_5404ddb6c01acca4_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_DEFINED
struct RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 {
    QInt _0;
    RecGroup0_0_QOption_kind_5404ddb6c01acca4 * _1;
    QArray * _2;
    QBoolSlot _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5, _0) == 0, layout_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5, _1) == 8, layout_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5, _2) == 16, layout_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5, _3) == 24, layout_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5) == 32, layout_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_194f294b44f1322f_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_194f294b44f1322f_DEFINED
struct RecGroup0_0_QTuple_Strin_194f294b44f1322f {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_194f294b44f1322f, _0) == 0, layout_RecGroup0_0_QTuple_Strin_194f294b44f1322f__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_194f294b44f1322f, _1) == 8, layout_RecGroup0_0_QTuple_Strin_194f294b44f1322f__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_194f294b44f1322f, _2) == 16, layout_RecGroup0_0_QTuple_Strin_194f294b44f1322f__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_194f294b44f1322f) == 24, layout_RecGroup0_0_QTuple_Strin_194f294b44f1322f_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_52d4a987f1a49725_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_52d4a987f1a49725_DEFINED
struct RecGroup0_0_QTuple_Strin_52d4a987f1a49725 {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_52d4a987f1a49725, _0) == 0, layout_RecGroup0_0_QTuple_Strin_52d4a987f1a49725__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_52d4a987f1a49725, _1) == 8, layout_RecGroup0_0_QTuple_Strin_52d4a987f1a49725__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_52d4a987f1a49725, _2) == 16, layout_RecGroup0_0_QTuple_Strin_52d4a987f1a49725__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_52d4a987f1a49725) == 24, layout_RecGroup0_0_QTuple_Strin_52d4a987f1a49725_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9_DEFINED
struct RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9 {
    QArray * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9, _0) == 0, layout_RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9, _1) == 8, layout_RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9) == 16, layout_RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_8fcb1094f58faf54_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_8fcb1094f58faf54_DEFINED
struct RecGroup0_0_QTuple_Self2_8fcb1094f58faf54 {
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
    QArray * _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self2_8fcb1094f58faf54, _0) == 0, layout_RecGroup0_0_QTuple_Self2_8fcb1094f58faf54__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Self2_8fcb1094f58faf54, _1) == 8, layout_RecGroup0_0_QTuple_Self2_8fcb1094f58faf54__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self2_8fcb1094f58faf54) == 16, layout_RecGroup0_0_QTuple_Self2_8fcb1094f58faf54_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_c5f45c993819c661_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_c5f45c993819c661_DEFINED
struct RecGroup0_0_QTuple_Self2_c5f45c993819c661 {
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self2_c5f45c993819c661, _0) == 0, layout_RecGroup0_0_QTuple_Self2_c5f45c993819c661__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self2_c5f45c993819c661) == 8, layout_RecGroup0_0_QTuple_Self2_c5f45c993819c661_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_701bb4382ecd036e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_701bb4382ecd036e_DEFINED
struct RecGroup0_0_QTuple_Strin_701bb4382ecd036e {
    QString * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    QBoolSlot _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_701bb4382ecd036e, _0) == 0, layout_RecGroup0_0_QTuple_Strin_701bb4382ecd036e__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_701bb4382ecd036e, _1) == 8, layout_RecGroup0_0_QTuple_Strin_701bb4382ecd036e__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_701bb4382ecd036e, _2) == 16, layout_RecGroup0_0_QTuple_Strin_701bb4382ecd036e__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_701bb4382ecd036e) == 24, layout_RecGroup0_0_QTuple_Strin_701bb4382ecd036e_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_44826dd1448b0684_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_44826dd1448b0684_DEFINED
struct RecGroup0_0_QTuple_Strin_44826dd1448b0684 {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
    QArray * _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_44826dd1448b0684, _0) == 0, layout_RecGroup0_0_QTuple_Strin_44826dd1448b0684__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_44826dd1448b0684, _1) == 8, layout_RecGroup0_0_QTuple_Strin_44826dd1448b0684__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_44826dd1448b0684, _2) == 16, layout_RecGroup0_0_QTuple_Strin_44826dd1448b0684__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_44826dd1448b0684, _3) == 24, layout_RecGroup0_0_QTuple_Strin_44826dd1448b0684__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_44826dd1448b0684) == 32, layout_RecGroup0_0_QTuple_Strin_44826dd1448b0684_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_3b978c5cdd954e30_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_3b978c5cdd954e30_DEFINED
struct RecGroup0_0_QTuple_Self2_3b978c5cdd954e30 {
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Self2_3b978c5cdd954e30, _0) == 0, layout_RecGroup0_0_QTuple_Self2_3b978c5cdd954e30__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_Self2_3b978c5cdd954e30) == 8, layout_RecGroup0_0_QTuple_Self2_3b978c5cdd954e30_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_7e6c6e26396f582e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_7e6c6e26396f582e_DEFINED
struct RecGroup0_0_QTuple_Strin_7e6c6e26396f582e {
    QString * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    QBoolSlot _2;
    QBoolSlot _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_7e6c6e26396f582e, _0) == 0, layout_RecGroup0_0_QTuple_Strin_7e6c6e26396f582e__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_7e6c6e26396f582e, _1) == 8, layout_RecGroup0_0_QTuple_Strin_7e6c6e26396f582e__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_7e6c6e26396f582e, _2) == 16, layout_RecGroup0_0_QTuple_Strin_7e6c6e26396f582e__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_7e6c6e26396f582e, _3) == 24, layout_RecGroup0_0_QTuple_Strin_7e6c6e26396f582e__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_7e6c6e26396f582e) == 32, layout_RecGroup0_0_QTuple_Strin_7e6c6e26396f582e_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73_DEFINED
struct RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73 {
    QArray * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73, _0) == 0, layout_RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73, _1) == 8, layout_RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73) == 16, layout_RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e_DEFINED
struct RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e {
    QInt _0;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _1;
    QString * _2;
    QVal _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e, _0) == 0, layout_RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e, _1) == 8, layout_RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e, _2) == 16, layout_RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e, _3) == 24, layout_RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e) == 32, layout_RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30_DEFINED
struct RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30 {
    RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30, _0) == 0, layout_RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30) == 8, layout_RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3_DEFINED
struct RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3 {
    QArray * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3, _0) == 0, layout_RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3, _1) == 8, layout_RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3) == 16, layout_RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_3e526ed08e667f25_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_3e526ed08e667f25_DEFINED
struct RecGroup0_0_QTuple_Strin_3e526ed08e667f25 {
    QString * _0;
    QVal _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_3e526ed08e667f25, _0) == 0, layout_RecGroup0_0_QTuple_Strin_3e526ed08e667f25__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_3e526ed08e667f25, _1) == 8, layout_RecGroup0_0_QTuple_Strin_3e526ed08e667f25__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_3e526ed08e667f25) == 16, layout_RecGroup0_0_QTuple_Strin_3e526ed08e667f25_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_8fa9737dd5face61_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_8fa9737dd5face61_DEFINED
struct RecGroup0_0_QTuple_QArra_8fa9737dd5face61 {
    QArray * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_8fa9737dd5face61, _0) == 0, layout_RecGroup0_0_QTuple_QArra_8fa9737dd5face61__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QArra_8fa9737dd5face61) == 8, layout_RecGroup0_0_QTuple_QArra_8fa9737dd5face61_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_13da4434cc3d7950_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_13da4434cc3d7950_DEFINED
struct RecGroup0_0_QTuple_Strin_13da4434cc3d7950 {
    QString * _0;
    QInt _1;
    QString * _2;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_13da4434cc3d7950, _0) == 0, layout_RecGroup0_0_QTuple_Strin_13da4434cc3d7950__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_13da4434cc3d7950, _1) == 8, layout_RecGroup0_0_QTuple_Strin_13da4434cc3d7950__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_13da4434cc3d7950, _2) == 16, layout_RecGroup0_0_QTuple_Strin_13da4434cc3d7950__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_13da4434cc3d7950, _3) == 24, layout_RecGroup0_0_QTuple_Strin_13da4434cc3d7950__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_13da4434cc3d7950) == 32, layout_RecGroup0_0_QTuple_Strin_13da4434cc3d7950_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_ab137605dc72ed05_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_ab137605dc72ed05_DEFINED
struct RecGroup0_0_QTuple_Strin_ab137605dc72ed05 {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_ab137605dc72ed05, _0) == 0, layout_RecGroup0_0_QTuple_Strin_ab137605dc72ed05__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_ab137605dc72ed05, _1) == 8, layout_RecGroup0_0_QTuple_Strin_ab137605dc72ed05__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_ab137605dc72ed05, _2) == 16, layout_RecGroup0_0_QTuple_Strin_ab137605dc72ed05__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_ab137605dc72ed05, _3) == 24, layout_RecGroup0_0_QTuple_Strin_ab137605dc72ed05__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_ab137605dc72ed05) == 32, layout_RecGroup0_0_QTuple_Strin_ab137605dc72ed05_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_8d79da5444c415a9_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_8d79da5444c415a9_DEFINED
struct RecGroup0_0_QTuple_Strin_8d79da5444c415a9 {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _3;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_8d79da5444c415a9, _0) == 0, layout_RecGroup0_0_QTuple_Strin_8d79da5444c415a9__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_8d79da5444c415a9, _1) == 8, layout_RecGroup0_0_QTuple_Strin_8d79da5444c415a9__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_8d79da5444c415a9, _2) == 16, layout_RecGroup0_0_QTuple_Strin_8d79da5444c415a9__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_8d79da5444c415a9, _3) == 24, layout_RecGroup0_0_QTuple_Strin_8d79da5444c415a9__3);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_8d79da5444c415a9) == 32, layout_RecGroup0_0_QTuple_Strin_8d79da5444c415a9_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e_DEFINED
struct RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e {
    QArray * _0;
    QInt _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e, _0) == 0, layout_RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e, _1) == 8, layout_RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e) == 16, layout_RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_0bf905da734c84fe_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_0bf905da734c84fe_DEFINED
struct RecGroup0_0_QTuple_QArra_0bf905da734c84fe {
    QArray * _0;
    QVal _1;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_0bf905da734c84fe, _0) == 0, layout_RecGroup0_0_QTuple_QArra_0bf905da734c84fe__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_0bf905da734c84fe, _1) == 8, layout_RecGroup0_0_QTuple_QArra_0bf905da734c84fe__1);
static_assert(sizeof(struct RecGroup0_0_QTuple_QArra_0bf905da734c84fe) == 16, layout_RecGroup0_0_QTuple_QArra_0bf905da734c84fe_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__0909b0b2decf3db9_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__0909b0b2decf3db9_DEFINED
struct RecGroup0_0_QTuple_QVal__0909b0b2decf3db9 {
    QVal _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    QBoolSlot _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__0909b0b2decf3db9, _0) == 0, layout_RecGroup0_0_QTuple_QVal__0909b0b2decf3db9__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__0909b0b2decf3db9, _1) == 8, layout_RecGroup0_0_QTuple_QVal__0909b0b2decf3db9__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_QVal__0909b0b2decf3db9, _2) == 16, layout_RecGroup0_0_QTuple_QVal__0909b0b2decf3db9__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_QVal__0909b0b2decf3db9) == 24, layout_RecGroup0_0_QTuple_QVal__0909b0b2decf3db9_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_edbf69e0a6017bff_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_edbf69e0a6017bff_DEFINED
struct RecGroup0_0_QTuple_Strin_edbf69e0a6017bff {
    QString * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    QVal _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_edbf69e0a6017bff, _0) == 0, layout_RecGroup0_0_QTuple_Strin_edbf69e0a6017bff__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_edbf69e0a6017bff, _1) == 8, layout_RecGroup0_0_QTuple_Strin_edbf69e0a6017bff__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_edbf69e0a6017bff, _2) == 16, layout_RecGroup0_0_QTuple_Strin_edbf69e0a6017bff__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_edbf69e0a6017bff) == 24, layout_RecGroup0_0_QTuple_Strin_edbf69e0a6017bff_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_tupl_05259466b555c52e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QOption_tupl_05259466b555c52e_DEFINED
struct RecGroup0_0_QOption_tupl_05259466b555c52e {
    int64_t tag;
    union {
        struct RecGroup0_0_QOption_tupl_05259466b555c52e_tupleField_payload {
            QVal _0;
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
            QBoolSlot _2;
        } qo_tupleField;
        struct RecGroup0_0_QOption_tupl_05259466b555c52e_tupleTypeBinding_payload {
            QString * _0;
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
            QVal _2;
        } qo_tupleTypeBinding;
        struct RecGroup0_0_QOption_tupl_05259466b555c52e_tupleTypeFormal_payload {
            QString * _0;
            QInt _1;
            RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
        } qo_tupleTypeFormal;
    } u;
};
static_assert(offsetof(struct RecGroup0_0_QOption_tupl_05259466b555c52e, u.qo_tupleField._0) == 8, layout_RecGroup0_0_QOption_tupl_05259466b555c52e_u_qo_tupleField__0);
static_assert(offsetof(struct RecGroup0_0_QOption_tupl_05259466b555c52e, u.qo_tupleField._1) == 16, layout_RecGroup0_0_QOption_tupl_05259466b555c52e_u_qo_tupleField__1);
static_assert(offsetof(struct RecGroup0_0_QOption_tupl_05259466b555c52e, u.qo_tupleField._2) == 24, layout_RecGroup0_0_QOption_tupl_05259466b555c52e_u_qo_tupleField__2);
static_assert(offsetof(struct RecGroup0_0_QOption_tupl_05259466b555c52e, u.qo_tupleTypeBinding._0) == 8, layout_RecGroup0_0_QOption_tupl_05259466b555c52e_u_qo_tupleTypeBinding__0);
static_assert(offsetof(struct RecGroup0_0_QOption_tupl_05259466b555c52e, u.qo_tupleTypeBinding._1) == 16, layout_RecGroup0_0_QOption_tupl_05259466b555c52e_u_qo_tupleTypeBinding__1);
static_assert(offsetof(struct RecGroup0_0_QOption_tupl_05259466b555c52e, u.qo_tupleTypeBinding._2) == 24, layout_RecGroup0_0_QOption_tupl_05259466b555c52e_u_qo_tupleTypeBinding__2);
static_assert(offsetof(struct RecGroup0_0_QOption_tupl_05259466b555c52e, u.qo_tupleTypeFormal._0) == 8, layout_RecGroup0_0_QOption_tupl_05259466b555c52e_u_qo_tupleTypeFormal__0);
static_assert(offsetof(struct RecGroup0_0_QOption_tupl_05259466b555c52e, u.qo_tupleTypeFormal._1) == 16, layout_RecGroup0_0_QOption_tupl_05259466b555c52e_u_qo_tupleTypeFormal__1);
static_assert(offsetof(struct RecGroup0_0_QOption_tupl_05259466b555c52e, u.qo_tupleTypeFormal._2) == 24, layout_RecGroup0_0_QOption_tupl_05259466b555c52e_u_qo_tupleTypeFormal__2);
static_assert(sizeof(struct RecGroup0_0_QOption_tupl_05259466b555c52e) == 32, layout_RecGroup0_0_QOption_tupl_05259466b555c52e_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_9e5a10d76b597163_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_9e5a10d76b597163_DEFINED
struct RecGroup0_0_QTuple_QArra_9e5a10d76b597163 {
    QArray * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_9e5a10d76b597163, _0) == 0, layout_RecGroup0_0_QTuple_QArra_9e5a10d76b597163__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QArra_9e5a10d76b597163) == 8, layout_RecGroup0_0_QTuple_QArra_9e5a10d76b597163_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_9090d707cc236f33_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_9090d707cc236f33_DEFINED
struct RecGroup0_0_QTuple_Strin_9090d707cc236f33 {
    QString * _0;
    QInt _1;
    QVal _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_9090d707cc236f33, _0) == 0, layout_RecGroup0_0_QTuple_Strin_9090d707cc236f33__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_9090d707cc236f33, _1) == 8, layout_RecGroup0_0_QTuple_Strin_9090d707cc236f33__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_9090d707cc236f33, _2) == 16, layout_RecGroup0_0_QTuple_Strin_9090d707cc236f33__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_9090d707cc236f33) == 24, layout_RecGroup0_0_QTuple_Strin_9090d707cc236f33_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf_DEFINED
struct RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf {
    QString * _0;
    QVal _1;
    QBoolSlot _2;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf, _0) == 0, layout_RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf, _1) == 8, layout_RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf, _2) == 16, layout_RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf__2);
static_assert(sizeof(struct RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf) == 24, layout_RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_0b526577c1ff0fea_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_0b526577c1ff0fea_DEFINED
struct RecGroup0_0_QTuple_QArra_0b526577c1ff0fea {
    QArray * _0;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_QArra_0b526577c1ff0fea, _0) == 0, layout_RecGroup0_0_QTuple_QArra_0b526577c1ff0fea__0);
static_assert(sizeof(struct RecGroup0_0_QTuple_QArra_0b526577c1ff0fea) == 8, layout_RecGroup0_0_QTuple_QArra_0b526577c1ff0fea_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_DEFINED
#define QUEST_TYPE_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_DEFINED
struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5 {
    int64_t tag;
    union {
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeAbstract_payload {
            QString * _0;
            QInt _1;
            RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
        } qo_typeAbstract;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeAlias_payload {
            QString * _0;
            QInt _1;
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _2;
        } qo_typeAlias;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeAll_payload {
            QArray * _0;
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
        } qo_typeAll;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeApp_payload {
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
            QArray * _1;
        } qo_typeApp;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeArray_payload {
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
        } qo_typeArray;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeAuto_payload {
            QString * _0;
            QInt _1;
            RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
            QArray * _3;
        } qo_typeAuto;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeException_payload {
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
        } qo_typeException;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeExternal_payload {
            QString * _0;
            QString * _1;
        } qo_typeExternal;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeFun_payload {
            QArray * _0;
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
        } qo_typeFun;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeMeta_payload {
            RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e * _0;
        } qo_typeMeta;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeOperator_payload {
            QArray * _0;
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
        } qo_typeOperator;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeOption_payload {
            QArray * _0;
        } qo_typeOption;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeOut_payload {
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
        } qo_typeOut;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typePath_payload {
            QString * _0;
            QInt _1;
            QString * _2;
            RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _3;
        } qo_typePath;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeRec_payload {
            QString * _0;
            QInt _1;
            RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _3;
        } qo_typeRec;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeRecGroup_payload {
            QArray * _0;
            QInt _1;
        } qo_typeRecGroup;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeRecord_payload {
            QArray * _0;
            QVal _1;
        } qo_typeRecord;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeTuple_payload {
            QArray * _0;
        } qo_typeTuple;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeVar_payload {
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
        } qo_typeVar;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeVariable_payload {
            QString * _0;
            QInt _1;
            QVal _2;
        } qo_typeVariable;
        struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_typeVariant_payload {
            QArray * _0;
        } qo_typeVariant;
    } u;
};
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAbstract._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAbstract__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAbstract._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAbstract__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAbstract._2) == 24, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAbstract__2);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAlias._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAlias__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAlias._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAlias__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAlias._2) == 24, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAlias__2);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAll._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAll__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAll._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAll__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeApp._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeApp__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeApp._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeApp__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeArray._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeArray__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAuto._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAuto__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAuto._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAuto__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAuto._2) == 24, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAuto__2);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeAuto._3) == 32, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeAuto__3);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeException._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeException__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeExternal._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeExternal__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeExternal._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeExternal__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeFun._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeFun__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeFun._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeFun__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeMeta._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeMeta__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeOperator._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeOperator__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeOperator._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeOperator__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeOption._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeOption__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeOut._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeOut__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typePath._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typePath__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typePath._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typePath__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typePath._2) == 24, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typePath__2);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typePath._3) == 32, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typePath__3);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeRec._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeRec__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeRec._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeRec__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeRec._2) == 24, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeRec__2);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeRec._3) == 32, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeRec__3);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeRecGroup._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeRecGroup__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeRecGroup._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeRecGroup__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeRecord._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeRecord__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeRecord._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeRecord__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeTuple._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeTuple__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeVar._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeVar__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeVariable._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeVariable__0);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeVariable._1) == 16, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeVariable__1);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeVariable._2) == 24, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeVariable__2);
static_assert(offsetof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5, u.qo_typeVariant._0) == 8, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_u_qo_typeVariant__0);
static_assert(sizeof(struct RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5) == 40, layout_RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5_size);
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_DEFINED
struct RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 {
    QInt _0;
    RecGroup0_0_QOption_type_8b0ae4b2c2d35fb5 * _1;
    QArray * _2;
    QBoolSlot _3;
    QVal _4;
    QArray * _5;
};
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874, _0) == 0, layout_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874__0);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874, _1) == 8, layout_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874__1);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874, _2) == 16, layout_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874__2);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874, _3) == 24, layout_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874__3);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874, _4) == 32, layout_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874__4);
static_assert(offsetof(struct RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874, _5) == 40, layout_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874__5);
static_assert(sizeof(struct RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874) == 48, layout_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_size);
#endif
#ifndef QUEST_TYPE_QTuple_String_String_String_DEFINED
#define QUEST_TYPE_QTuple_String_String_String_DEFINED
struct QTuple_String_String_String {
    QString * _0;
    QString * _1;
    QString * _2;
};
static_assert(offsetof(struct QTuple_String_String_String, _0) == 0, layout_QTuple_String_String_String__0);
static_assert(offsetof(struct QTuple_String_String_String, _1) == 8, layout_QTuple_String_String_String__1);
static_assert(offsetof(struct QTuple_String_String_String, _2) == 16, layout_QTuple_String_String_String__2);
static_assert(sizeof(struct QTuple_String_String_String) == 24, layout_QTuple_String_String_String_size);
#endif
#ifndef QUEST_TYPE_QOption_interfaceUnit_moduleUnit_programUnit_DEFINED
#define QUEST_TYPE_QOption_interfaceUnit_moduleUnit_programUnit_DEFINED
struct QOption_interfaceUnit_moduleUnit_programUnit {
    int64_t tag;
};
static_assert(sizeof(struct QOption_interfaceUnit_moduleUnit_programUnit) == 8, layout_QOption_interfaceUnit_moduleUnit_programUnit_size);
#endif
#ifndef QUEST_TYPE_QTuple_QArray_String_QVal_String_DEFINED
#define QUEST_TYPE_QTuple_QArray_String_QVal_String_DEFINED
struct QTuple_QArray_String_QVal_String {
    QArray * _0;
    QVal _1;
    QString * _2;
};
static_assert(offsetof(struct QTuple_QArray_String_QVal_String, _0) == 0, layout_QTuple_QArray_String_QVal_String__0);
static_assert(offsetof(struct QTuple_QArray_String_QVal_String, _1) == 8, layout_QTuple_QArray_String_QVal_String__1);
static_assert(offsetof(struct QTuple_QArray_String_QVal_String, _2) == 16, layout_QTuple_QArray_String_QVal_String__2);
static_assert(sizeof(struct QTuple_QArray_String_QVal_String) == 24, layout_QTuple_QArray_String_QVal_String_size);
#endif
#ifndef QUEST_TYPE_QTuple_QOption_interface_d389162375b8ce53_DEFINED
#define QUEST_TYPE_QTuple_QOption_interface_d389162375b8ce53_DEFINED
struct QTuple_QOption_interface_d389162375b8ce53 {
    QOption_interfaceUnit_moduleUnit_programUnit * _0;
    QString * _1;
    QVal _2;
    QTuple_QArray_String_QVal_String * _3;
    QVal _4;
    QVal _5;
    QVal _6;
    QVal _7;
};
static_assert(offsetof(struct QTuple_QOption_interface_d389162375b8ce53, _0) == 0, layout_QTuple_QOption_interface_d389162375b8ce53__0);
static_assert(offsetof(struct QTuple_QOption_interface_d389162375b8ce53, _1) == 8, layout_QTuple_QOption_interface_d389162375b8ce53__1);
static_assert(offsetof(struct QTuple_QOption_interface_d389162375b8ce53, _2) == 16, layout_QTuple_QOption_interface_d389162375b8ce53__2);
static_assert(offsetof(struct QTuple_QOption_interface_d389162375b8ce53, _3) == 24, layout_QTuple_QOption_interface_d389162375b8ce53__3);
static_assert(offsetof(struct QTuple_QOption_interface_d389162375b8ce53, _4) == 32, layout_QTuple_QOption_interface_d389162375b8ce53__4);
static_assert(offsetof(struct QTuple_QOption_interface_d389162375b8ce53, _5) == 40, layout_QTuple_QOption_interface_d389162375b8ce53__5);
static_assert(offsetof(struct QTuple_QOption_interface_d389162375b8ce53, _6) == 48, layout_QTuple_QOption_interface_d389162375b8ce53__6);
static_assert(offsetof(struct QTuple_QOption_interface_d389162375b8ce53, _7) == 56, layout_QTuple_QOption_interface_d389162375b8ce53__7);
static_assert(sizeof(struct QTuple_QOption_interface_d389162375b8ce53) == 64, layout_QTuple_QOption_interface_d389162375b8ce53_size);
#endif
#ifndef QUEST_TYPE_QTuple_String_String_Real_String_String_DEFINED
#define QUEST_TYPE_QTuple_String_String_Real_String_String_DEFINED
struct QTuple_String_String_Real_String_String {
    QString * _0;
    QString * _1;
    QReal _2;
    QString * _3;
    QString * _4;
};
static_assert(offsetof(struct QTuple_String_String_Real_String_String, _0) == 0, layout_QTuple_String_String_Real_String_String__0);
static_assert(offsetof(struct QTuple_String_String_Real_String_String, _1) == 8, layout_QTuple_String_String_Real_String_String__1);
static_assert(offsetof(struct QTuple_String_String_Real_String_String, _2) == 16, layout_QTuple_String_String_Real_String_String__2);
static_assert(offsetof(struct QTuple_String_String_Real_String_String, _3) == 24, layout_QTuple_String_String_Real_String_String__3);
static_assert(offsetof(struct QTuple_String_String_Real_String_String, _4) == 32, layout_QTuple_String_String_Real_String_String__4);
static_assert(sizeof(struct QTuple_String_String_Real_String_String) == 40, layout_QTuple_String_String_Real_String_String_size);
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_QVal_end_QVal_DEFINED
#define QUEST_TYPE_QTuple_QTuple_QVal_end_QVal_DEFINED
struct QTuple_QTuple_QVal_end_QVal {
    QTuple_QVal * _0;
    QVal _1;
};
static_assert(offsetof(struct QTuple_QTuple_QVal_end_QVal, _0) == 0, layout_QTuple_QTuple_QVal_end_QVal__0);
static_assert(offsetof(struct QTuple_QTuple_QVal_end_QVal, _1) == 8, layout_QTuple_QTuple_QVal_end_QVal__1);
static_assert(sizeof(struct QTuple_QTuple_QVal_end_QVal) == 16, layout_QTuple_QTuple_QVal_end_QVal_size);
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45_DEFINED
#define QUEST_TYPE_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45_DEFINED
struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45 {
    Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal * _0;
    Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal * _1;
    Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal * _2;
    QVal _3;
    QVal _4;
    QVal _5;
    QVal _6;
    QVal _7;
    QVal _8;
    QVal _9;
    QString * _10;
    QVal _11;
    QVal _12;
    QVal _13;
    QTuple_QTuple_QVal_end_QVal * _14;
    QVal _15;
    QVal _16;
    QVal _17;
    QBoolSlot _18;
    QBoolSlot _19;
    QBoolSlot _20;
    QBoolSlot _21;
    QVal _22;
};
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _0) == 0, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__0);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _1) == 8, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__1);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _2) == 16, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__2);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _3) == 24, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__3);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _4) == 32, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__4);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _5) == 40, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__5);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _6) == 48, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__6);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _7) == 56, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__7);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _8) == 64, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__8);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _9) == 72, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__9);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _10) == 80, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__10);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _11) == 88, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__11);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _12) == 96, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__12);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _13) == 104, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__13);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _14) == 112, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__14);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _15) == 120, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__15);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _16) == 128, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__16);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _17) == 136, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__17);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _18) == 144, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__18);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _19) == 152, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__19);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _20) == 160, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__20);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _21) == 168, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__21);
static_assert(offsetof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45, _22) == 176, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45__22);
static_assert(sizeof(struct Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45) == 184, layout_Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45_size);
#endif
typedef QTuple_RecGroup0_0_QOption_sigK_4e244b417c5c4821_end_Int * quest_type_questlang__modules__InterfaceCompiler_GroupedSignature;
typedef QTuple_QTuple_String_QVa_e81f1644ad776238 * quest_type_questlang__modules__InterfaceCompiler_CompiledInterface;
typedef QClosure * quest_type_questlang__modules__InterfaceCompiler_OnCompiled;
typedef QTuple_String_String_QVal_String_QArray_String * quest_type_questlang__modules__InterfaceCompiler_InterfaceArtifacts;
typedef QString * quest_sig_questlang__modules__InterfaceCompiler_qiSchemaType;
typedef QString * (*quest_sig_questlang__modules__InterfaceCompiler_formatTypeForQi)(RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * t);
typedef QString * (*quest_sig_questlang__modules__InterfaceCompiler_formatKindForQi)(RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * k);
typedef RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * (*quest_sig_questlang__modules__InterfaceCompiler_parseTypeString)(QString * text);
typedef QArray * (*quest_sig_questlang__modules__InterfaceCompiler_typeSignatures)(QTuple_String_QVal_QVal_Bool * decl);
typedef QString * (*quest_sig_questlang__modules__InterfaceCompiler_compileInterfaceToQi)(QTuple_String_QVal_QVal_Bool * decl, Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal * scope, QVal source, QArray * deps);
typedef QTuple_QTuple_String_QVa_e81f1644ad776238 * (*quest_sig_questlang__modules__InterfaceCompiler_compileInterfaceFile)(QString * file, QVal outputDir, QArray * includePaths, QVal buildDir, QVal programDir, QBool writeQi, QVal onCompiled, QTuple_QVal * res);
typedef QVal (*quest_sig_questlang__modules__InterfaceCompiler_compiledInterface)(QString * qiFile);
typedef QTuple_String_String_QVal_String_QArray_String * (*quest_sig_questlang__modules__InterfaceCompiler_ensureResolvedInterfaceArtifacts)(QTuple_QOption_interface_d389162375b8ce53 * resolved, QString * buildDir, QVal onCompiled, QTuple_QVal * res);
typedef QArray * (*quest_sig_questlang__modules__InterfaceCompiler_indirectInterfaceRefs)(QArray * direct, QArray * includePaths, QVal programDir, QTuple_QVal * res);
typedef Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal * (*quest_sig_questlang__modules__InterfaceCompiler_loadInterfaceFromQiFile)(QString * file, Rec0_QTuple_Rec0_QTuple_QVal__355315d3e2ef7a45 * e);
#ifdef __cplusplus
}
#endif
#endif
