#ifndef QUEST_INTF_QUESTLANG__MODULES__GRAPH_H
#define QUEST_INTF_QUESTLANG__MODULES__GRAPH_H
#include "quest_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "questlang/types/symbols.int.h"
#include "questlang/typechecker/typedast.int.h"
#include "questlang/modules/units.int.h"
#include "questlang/modules/paths.int.h"
#include "collections/hashmap.int.h"
#include "util/maybe.int.h"
#ifndef QUEST_TYPE_QTuple_QArray_String_QVal_String_TYPEDEF
#define QUEST_TYPE_QTuple_QArray_String_QVal_String_TYPEDEF
typedef struct QTuple_QArray_String_QVal_String QTuple_QArray_String_QVal_String;
#endif
#ifndef QUEST_TYPE_QOption_interfaceUnit_moduleUnit_programUnit_TYPEDEF
#define QUEST_TYPE_QOption_interfaceUnit_moduleUnit_programUnit_TYPEDEF
typedef struct QOption_interfaceUnit_moduleUnit_programUnit QOption_interfaceUnit_moduleUnit_programUnit;
#endif
#ifndef QUEST_TYPE_QTuple_QOption_interface_d389162375b8ce53_TYPEDEF
#define QUEST_TYPE_QTuple_QOption_interface_d389162375b8ce53_TYPEDEF
typedef struct QTuple_QOption_interface_d389162375b8ce53 QTuple_QOption_interface_d389162375b8ce53;
#endif
#ifndef QUEST_TYPE_QTuple_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_QVal_TYPEDEF
typedef struct QTuple_QVal QTuple_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_String_String_String_TYPEDEF
#define QUEST_TYPE_QTuple_String_String_String_TYPEDEF
typedef struct QTuple_String_String_String QTuple_String_String_String;
#endif
#ifndef QUEST_TYPE_QTuple_QOption_interface_07fbde0d9fbdd87d_TYPEDEF
#define QUEST_TYPE_QTuple_QOption_interface_07fbde0d9fbdd87d_TYPEDEF
typedef struct QTuple_QOption_interface_07fbde0d9fbdd87d QTuple_QOption_interface_07fbde0d9fbdd87d;
#endif
#ifndef QUEST_TYPE_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal_TYPEDEF
#define QUEST_TYPE_Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal_TYPEDEF
typedef struct Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_483bc82e07ff306c_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_483bc82e07ff306c_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_483bc82e07ff306c RecGroup0_0_QTuple_Strin_483bc82e07ff306c;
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
#ifndef QUEST_TYPE_QTuple_String_String_TYPEDEF
#define QUEST_TYPE_QTuple_String_String_TYPEDEF
typedef struct QTuple_String_String QTuple_String_String;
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
#ifndef QUEST_TYPE_QTuple_String_Int_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_end_TYPEDEF
#define QUEST_TYPE_QTuple_String_Int_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_end_TYPEDEF
typedef struct QTuple_String_Int_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_end QTuple_String_Int_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_end;
#endif
#ifndef QUEST_TYPE_QTuple_String_QTuple_Str_85391db4e01c70d4_TYPEDEF
#define QUEST_TYPE_QTuple_String_QTuple_Str_85391db4e01c70d4_TYPEDEF
typedef struct QTuple_String_QTuple_Str_85391db4e01c70d4 QTuple_String_QTuple_Str_85391db4e01c70d4;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_fab16336be4cabfe_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_fab16336be4cabfe_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_fab16336be4cabfe RecGroup0_0_QTuple_Self1_fab16336be4cabfe;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_9b55f0215665b13a_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_9b55f0215665b13a_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_9b55f0215665b13a RecGroup0_0_QTuple_QArra_9b55f0215665b13a;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_b260344659caff87_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_b260344659caff87_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_b260344659caff87 RecGroup0_0_QTuple_Self1_b260344659caff87;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_8836753e3a1c5f62_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_8836753e3a1c5f62_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_8836753e3a1c5f62 RecGroup0_0_QTuple_Self1_8836753e3a1c5f62;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_RecGr_5fdc3cf5ee7917a6_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_RecGr_5fdc3cf5ee7917a6_TYPEDEF
typedef struct RecGroup0_0_QTuple_RecGr_5fdc3cf5ee7917a6 RecGroup0_0_QTuple_RecGr_5fdc3cf5ee7917a6;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_d463187f9275ff27_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_d463187f9275ff27_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_d463187f9275ff27 RecGroup0_0_QTuple_QArra_d463187f9275ff27;
#endif
#ifndef QUEST_TYPE_QTuple_Bool_TYPEDEF
#define QUEST_TYPE_QTuple_Bool_TYPEDEF
typedef struct QTuple_Bool QTuple_Bool;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_e581d81a39670327_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_e581d81a39670327_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_Q_e581d81a39670327 RecGroup0_0_QTuple_Int_Q_e581d81a39670327;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_90c6e954c1fa0a54_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_90c6e954c1fa0a54_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_90c6e954c1fa0a54 RecGroup0_0_QTuple_Self1_90c6e954c1fa0a54;
#endif
#ifndef QUEST_TYPE_QTuple_Char_TYPEDEF
#define QUEST_TYPE_QTuple_Char_TYPEDEF
typedef struct QTuple_Char QTuple_Char;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_dcbdf6382dc91cfd_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_dcbdf6382dc91cfd_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_dcbdf6382dc91cfd RecGroup0_0_QTuple_Self1_dcbdf6382dc91cfd;
#endif
#ifndef QUEST_TYPE_QTuple_String_QVal_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_String_QVal_QVal_TYPEDEF
typedef struct QTuple_String_QVal_QVal QTuple_String_QVal_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_String_TYPEDEF
#define QUEST_TYPE_QTuple_String_TYPEDEF
typedef struct QTuple_String QTuple_String;
#endif
#ifndef QUEST_TYPE_QTuple_String_RecGroup0__9fecd6bd8d0560c7_TYPEDEF
#define QUEST_TYPE_QTuple_String_RecGroup0__9fecd6bd8d0560c7_TYPEDEF
typedef struct QTuple_String_RecGroup0__9fecd6bd8d0560c7 QTuple_String_RecGroup0__9fecd6bd8d0560c7;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_404ac5ec933d6f9a_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_404ac5ec933d6f9a_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_404ac5ec933d6f9a RecGroup0_0_QTuple_Strin_404ac5ec933d6f9a;
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QTuple_2defab77a8ed6d7e_TYPEDEF
#define QUEST_TYPE_QTuple_Int_String_QTuple_2defab77a8ed6d7e_TYPEDEF
typedef struct QTuple_Int_String_QTuple_2defab77a8ed6d7e QTuple_Int_String_QTuple_2defab77a8ed6d7e;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_292506058d609ddf_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_292506058d609ddf_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_292506058d609ddf RecGroup0_0_QTuple_QArra_292506058d609ddf;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_4c9fcfc337ab5d00_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_4c9fcfc337ab5d00_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_4c9fcfc337ab5d00 RecGroup0_0_QTuple_Self1_4c9fcfc337ab5d00;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_9442c493c2eb72d4_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_9442c493c2eb72d4_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_9442c493c2eb72d4 RecGroup0_0_QTuple_Self1_9442c493c2eb72d4;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_5442f347e79f4686_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_5442f347e79f4686_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_5442f347e79f4686 RecGroup0_0_QTuple_Self1_5442f347e79f4686;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_8d3e1e9beeb6ee1c_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_8d3e1e9beeb6ee1c_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_8d3e1e9beeb6ee1c RecGroup0_0_QTuple_Self1_8d3e1e9beeb6ee1c;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_R_a2af5c7f10542e7d_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_R_a2af5c7f10542e7d_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_R_a2af5c7f10542e7d RecGroup0_0_QTuple_Int_R_a2af5c7f10542e7d;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_bf601c35898af808_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_bf601c35898af808_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_bf601c35898af808 RecGroup0_0_QTuple_Self1_bf601c35898af808;
#endif
#ifndef QUEST_TYPE_QTuple_Int_TYPEDEF
#define QUEST_TYPE_QTuple_Int_TYPEDEF
typedef struct QTuple_Int QTuple_Int;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1729cd97610e699a_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1729cd97610e699a_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_1729cd97610e699a RecGroup0_0_QTuple_Self1_1729cd97610e699a;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__d39ed9a9ef8cc829_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__d39ed9a9ef8cc829_TYPEDEF
typedef struct RecGroup0_0_QTuple_QVal__d39ed9a9ef8cc829 RecGroup0_0_QTuple_QVal__d39ed9a9ef8cc829;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_af93f1124674af68_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_af93f1124674af68_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_af93f1124674af68 RecGroup0_0_QTuple_Self1_af93f1124674af68;
#endif
#ifndef QUEST_TYPE_QTuple_Real_TYPEDEF
#define QUEST_TYPE_QTuple_Real_TYPEDEF
typedef struct QTuple_Real QTuple_Real;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_41e794d10bccadff_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_41e794d10bccadff_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_41e794d10bccadff RecGroup0_0_QTuple_Int_S_41e794d10bccadff;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_5f2f6206589962c7_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_5f2f6206589962c7_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_5f2f6206589962c7 RecGroup0_0_QTuple_QArra_5f2f6206589962c7;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1ef1355cd90039b3_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1ef1355cd90039b3_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_1ef1355cd90039b3 RecGroup0_0_QTuple_Self1_1ef1355cd90039b3;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_f0d2d683416fe4f3_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_f0d2d683416fe4f3_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_f0d2d683416fe4f3 RecGroup0_0_QTuple_Int_S_f0d2d683416fe4f3;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_a43b007ce5fa2139_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_a43b007ce5fa2139_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_a43b007ce5fa2139 RecGroup0_0_QTuple_Self1_a43b007ce5fa2139;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_b9cae57dfcd8dfb9_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_b9cae57dfcd8dfb9_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_b9cae57dfcd8dfb9 RecGroup0_0_QTuple_QArra_b9cae57dfcd8dfb9;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_f4ba2f17a39323c4_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_f4ba2f17a39323c4_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_f4ba2f17a39323c4 RecGroup0_0_QTuple_Self1_f4ba2f17a39323c4;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_545c9ab19826e3b4_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_545c9ab19826e3b4_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_545c9ab19826e3b4 RecGroup0_0_QTuple_Self1_545c9ab19826e3b4;
#endif
#ifndef QUEST_TYPE_QTuple_String_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_end_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_String_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_end_QVal_TYPEDEF
typedef struct QTuple_String_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_end_QVal QTuple_String_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_end_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_String_QTuple_String_RecGroup0__9fecd6bd8d0560c7_end_TYPEDEF
#define QUEST_TYPE_QTuple_String_QTuple_String_RecGroup0__9fecd6bd8d0560c7_end_TYPEDEF
typedef struct QTuple_String_QTuple_String_RecGroup0__9fecd6bd8d0560c7_end QTuple_String_QTuple_String_RecGroup0__9fecd6bd8d0560c7_end;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_b74102672eca539f_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_b74102672eca539f_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_b74102672eca539f RecGroup0_0_QTuple_Self1_b74102672eca539f;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_29525af08806d4a2_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_29525af08806d4a2_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_29525af08806d4a2 RecGroup0_0_QTuple_Strin_29525af08806d4a2;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_21b11b2b126b887b_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_21b11b2b126b887b_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_21b11b2b126b887b RecGroup0_0_QTuple_Self1_21b11b2b126b887b;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_5de2522f6f01c5ae_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_5de2522f6f01c5ae_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_5de2522f6f01c5ae RecGroup0_0_QTuple_Self1_5de2522f6f01c5ae;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_expr_6b553666e6aa7a2e_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QOption_expr_6b553666e6aa7a2e_TYPEDEF
typedef struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e RecGroup0_0_QOption_expr_6b553666e6aa7a2e;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_R_b23be0789f25d50c_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_R_b23be0789f25d50c_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_R_b23be0789f25d50c RecGroup0_0_QTuple_Int_R_b23be0789f25d50c;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_b9a1bb02074204e6_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_b9a1bb02074204e6_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self1_b9a1bb02074204e6 RecGroup0_0_QTuple_Self1_b9a1bb02074204e6;
#endif
#ifndef QUEST_TYPE_QTuple_Int_QArray_String_String_QVal_QVal_QVal_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_Int_QArray_String_String_QVal_QVal_QVal_QVal_TYPEDEF
typedef struct QTuple_Int_QArray_String_String_QVal_QVal_QVal_QVal QTuple_Int_QArray_String_String_QVal_QVal_QVal_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_QArray_QTuple_Int_d79d7cafddc41222_TYPEDEF
#define QUEST_TYPE_QTuple_QArray_QTuple_Int_d79d7cafddc41222_TYPEDEF
typedef struct QTuple_QArray_QTuple_Int_d79d7cafddc41222 QTuple_QArray_QTuple_Int_d79d7cafddc41222;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_e99580a84de8c322_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_e99580a84de8c322_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_e99580a84de8c322 RecGroup0_0_QTuple_Strin_e99580a84de8c322;
#endif
#ifndef QUEST_TYPE_QTuple_String_Int_RecGro_69ac95750816981a_TYPEDEF
#define QUEST_TYPE_QTuple_String_Int_RecGro_69ac95750816981a_TYPEDEF
typedef struct QTuple_String_Int_RecGro_69ac95750816981a QTuple_String_Int_RecGro_69ac95750816981a;
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QTuple_String_Int_RecGro_69ac95750816981a_end_TYPEDEF
#define QUEST_TYPE_QTuple_Int_String_QTuple_String_Int_RecGro_69ac95750816981a_end_TYPEDEF
typedef struct QTuple_Int_String_QTuple_String_Int_RecGro_69ac95750816981a_end QTuple_Int_String_QTuple_String_Int_RecGro_69ac95750816981a_end;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_String_4f1b426d41f532f7_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_Int_String_4f1b426d41f532f7_TYPEDEF
typedef struct QTuple_QTuple_Int_String_4f1b426d41f532f7 QTuple_QTuple_Int_String_4f1b426d41f532f7;
#endif
#ifndef QUEST_TYPE_QTuple_QArray_QTuple_Int_String_9736f65ace83b7a1_TYPEDEF
#define QUEST_TYPE_QTuple_QArray_QTuple_Int_String_9736f65ace83b7a1_TYPEDEF
typedef struct QTuple_QArray_QTuple_Int_String_9736f65ace83b7a1 QTuple_QArray_QTuple_Int_String_9736f65ace83b7a1;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_7770364417349390_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_7770364417349390_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_S_7770364417349390 RecGroup0_0_QTuple_Int_S_7770364417349390;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self3_74d42ac4be0de68a_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Self3_74d42ac4be0de68a_TYPEDEF
typedef struct RecGroup0_0_QTuple_Self3_74d42ac4be0de68a RecGroup0_0_QTuple_Self3_74d42ac4be0de68a;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_41b6ed391d41002d_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_41b6ed391d41002d_TYPEDEF
typedef struct RecGroup0_0_QTuple_QArra_41b6ed391d41002d RecGroup0_0_QTuple_QArra_41b6ed391d41002d;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_7fa1ef5f199aee5d_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_7fa1ef5f199aee5d_TYPEDEF
typedef struct RecGroup0_0_QTuple_Strin_7fa1ef5f199aee5d RecGroup0_0_QTuple_Strin_7fa1ef5f199aee5d;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_TYPEDEF
typedef struct RecGroup0_0_QOption_bind_8d5ead5468e5fe9f RecGroup0_0_QOption_bind_8d5ead5468e5fe9f;
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_4b4982d3068c01ea_TYPEDEF
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_4b4982d3068c01ea_TYPEDEF
typedef struct RecGroup0_0_QTuple_Int_Q_4b4982d3068c01ea RecGroup0_0_QTuple_Int_Q_4b4982d3068c01ea;
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_QVal_end_QVal_TYPEDEF
#define QUEST_TYPE_QTuple_QTuple_QVal_end_QVal_TYPEDEF
typedef struct QTuple_QTuple_QVal_end_QVal QTuple_QTuple_QVal_end_QVal;
#endif
#ifndef QUEST_TYPE_QTuple_String_Rec0_QTupl_4ef84ee83c51c074_TYPEDEF
#define QUEST_TYPE_QTuple_String_Rec0_QTupl_4ef84ee83c51c074_TYPEDEF
typedef struct QTuple_String_Rec0_QTupl_4ef84ee83c51c074 QTuple_String_Rec0_QTupl_4ef84ee83c51c074;
#endif
#ifndef QUEST_TYPE_QTuple_QArray_String_QVal_String_DEFINED
#define QUEST_TYPE_QTuple_QArray_String_QVal_String_DEFINED
struct QTuple_QArray_String_QVal_String {
    QArray * _0;
    QVal _1;
    QString * _2;
};
#endif
#ifndef QUEST_TYPE_QOption_interfaceUnit_moduleUnit_programUnit_DEFINED
#define QUEST_TYPE_QOption_interfaceUnit_moduleUnit_programUnit_DEFINED
struct QOption_interfaceUnit_moduleUnit_programUnit {
    int64_t tag;
};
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
#endif
#ifndef QUEST_TYPE_QTuple_QVal_DEFINED
#define QUEST_TYPE_QTuple_QVal_DEFINED
struct QTuple_QVal {
    QVal _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_String_String_DEFINED
#define QUEST_TYPE_QTuple_String_String_String_DEFINED
struct QTuple_String_String_String {
    QString * _0;
    QString * _1;
    QString * _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_QOption_interface_07fbde0d9fbdd87d_DEFINED
#define QUEST_TYPE_QTuple_QOption_interface_07fbde0d9fbdd87d_DEFINED
struct QTuple_QOption_interface_07fbde0d9fbdd87d {
    QOption_interfaceUnit_moduleUnit_programUnit * _0;
    QString * _1;
    QVal _2;
    QVal _3;
    QVal _4;
    QBoolSlot _5;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_483bc82e07ff306c_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_483bc82e07ff306c_DEFINED
struct RecGroup0_0_QTuple_Strin_483bc82e07ff306c {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_194f294b44f1322f_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_194f294b44f1322f_DEFINED
struct RecGroup0_0_QTuple_Strin_194f294b44f1322f {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_52d4a987f1a49725_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_52d4a987f1a49725_DEFINED
struct RecGroup0_0_QTuple_Strin_52d4a987f1a49725 {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9_DEFINED
struct RecGroup0_0_QTuple_QArra_ad6fb8ee47ebf8e9 {
    QArray * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_8fcb1094f58faf54_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_8fcb1094f58faf54_DEFINED
struct RecGroup0_0_QTuple_Self2_8fcb1094f58faf54 {
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
    QArray * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_c5f45c993819c661_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_c5f45c993819c661_DEFINED
struct RecGroup0_0_QTuple_Self2_c5f45c993819c661 {
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_701bb4382ecd036e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_701bb4382ecd036e_DEFINED
struct RecGroup0_0_QTuple_Strin_701bb4382ecd036e {
    QString * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    QBoolSlot _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_44826dd1448b0684_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_44826dd1448b0684_DEFINED
struct RecGroup0_0_QTuple_Strin_44826dd1448b0684 {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
    QArray * _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_3b978c5cdd954e30_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_3b978c5cdd954e30_DEFINED
struct RecGroup0_0_QTuple_Self2_3b978c5cdd954e30 {
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_String_DEFINED
#define QUEST_TYPE_QTuple_String_String_DEFINED
struct QTuple_String_String {
    QString * _0;
    QString * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_7e6c6e26396f582e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_7e6c6e26396f582e_DEFINED
struct RecGroup0_0_QTuple_Strin_7e6c6e26396f582e {
    QString * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    QBoolSlot _2;
    QBoolSlot _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73_DEFINED
struct RecGroup0_0_QTuple_QArra_cf1fea11f4f1fd73 {
    QArray * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e_DEFINED
struct RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e {
    QInt _0;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _1;
    QString * _2;
    QVal _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30_DEFINED
struct RecGroup0_0_QTuple_QTupl_5b183cfbae3e8a30 {
    RecGroup0_0_QTuple_Int_S_e030b7b17c66d57e * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3_DEFINED
struct RecGroup0_0_QTuple_QArra_4e8cc7c4db8085f3 {
    QArray * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_3e526ed08e667f25_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_3e526ed08e667f25_DEFINED
struct RecGroup0_0_QTuple_Strin_3e526ed08e667f25 {
    QString * _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_8fa9737dd5face61_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_8fa9737dd5face61_DEFINED
struct RecGroup0_0_QTuple_QArra_8fa9737dd5face61 {
    QArray * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_13da4434cc3d7950_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_13da4434cc3d7950_DEFINED
struct RecGroup0_0_QTuple_Strin_13da4434cc3d7950 {
    QString * _0;
    QInt _1;
    QString * _2;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_ab137605dc72ed05_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_ab137605dc72ed05_DEFINED
struct RecGroup0_0_QTuple_Strin_ab137605dc72ed05 {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_8d79da5444c415a9_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_8d79da5444c415a9_DEFINED
struct RecGroup0_0_QTuple_Strin_8d79da5444c415a9 {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e_DEFINED
struct RecGroup0_0_QTuple_QArra_33bcb62f0fe20d1e {
    QArray * _0;
    QInt _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_0bf905da734c84fe_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_0bf905da734c84fe_DEFINED
struct RecGroup0_0_QTuple_QArra_0bf905da734c84fe {
    QArray * _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__0909b0b2decf3db9_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__0909b0b2decf3db9_DEFINED
struct RecGroup0_0_QTuple_QVal__0909b0b2decf3db9 {
    QVal _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    QBoolSlot _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_edbf69e0a6017bff_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_edbf69e0a6017bff_DEFINED
struct RecGroup0_0_QTuple_Strin_edbf69e0a6017bff {
    QString * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    QVal _2;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_9e5a10d76b597163_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_9e5a10d76b597163_DEFINED
struct RecGroup0_0_QTuple_QArra_9e5a10d76b597163 {
    QArray * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_9090d707cc236f33_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_9090d707cc236f33_DEFINED
struct RecGroup0_0_QTuple_Strin_9090d707cc236f33 {
    QString * _0;
    QInt _1;
    QVal _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf_DEFINED
struct RecGroup0_0_QTuple_Strin_5b49b3573fbebbdf {
    QString * _0;
    QVal _1;
    QBoolSlot _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_0b526577c1ff0fea_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_0b526577c1ff0fea_DEFINED
struct RecGroup0_0_QTuple_QArra_0b526577c1ff0fea {
    QArray * _0;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d_DEFINED
struct RecGroup0_0_QTuple_Self2_8d20e21e0b0ba87d {
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_Int_DEFINED
#define QUEST_TYPE_QTuple_String_Int_DEFINED
struct QTuple_String_Int {
    QString * _0;
    QInt _1;
};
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
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_DEFINED
struct RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 {
    QInt _0;
    RecGroup0_0_QOption_kind_5404ddb6c01acca4 * _1;
    QArray * _2;
    QBoolSlot _3;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_Int_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_end_DEFINED
#define QUEST_TYPE_QTuple_String_Int_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_end_DEFINED
struct QTuple_String_Int_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_end {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_QTuple_Str_85391db4e01c70d4_DEFINED
#define QUEST_TYPE_QTuple_String_QTuple_Str_85391db4e01c70d4_DEFINED
struct QTuple_String_QTuple_Str_85391db4e01c70d4 {
    QString * _0;
    QTuple_String_Int_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_end * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_fab16336be4cabfe_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_fab16336be4cabfe_DEFINED
struct RecGroup0_0_QTuple_Self1_fab16336be4cabfe {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    QArray * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_9b55f0215665b13a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_9b55f0215665b13a_DEFINED
struct RecGroup0_0_QTuple_QArra_9b55f0215665b13a {
    QArray * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_b260344659caff87_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_b260344659caff87_DEFINED
struct RecGroup0_0_QTuple_Self1_b260344659caff87 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_8836753e3a1c5f62_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_8836753e3a1c5f62_DEFINED
struct RecGroup0_0_QTuple_Self1_8836753e3a1c5f62 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_RecGr_5fdc3cf5ee7917a6_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_RecGr_5fdc3cf5ee7917a6_DEFINED
struct RecGroup0_0_QTuple_RecGr_5fdc3cf5ee7917a6 {
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_d463187f9275ff27_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_d463187f9275ff27_DEFINED
struct RecGroup0_0_QTuple_QArra_d463187f9275ff27 {
    QArray * _0;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
};
#endif
#ifndef QUEST_TYPE_QTuple_Bool_DEFINED
#define QUEST_TYPE_QTuple_Bool_DEFINED
struct QTuple_Bool {
    QBoolSlot _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_e581d81a39670327_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_e581d81a39670327_DEFINED
struct RecGroup0_0_QTuple_Int_Q_e581d81a39670327 {
    QInt _0;
    QArray * _1;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
    QVal _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_90c6e954c1fa0a54_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_90c6e954c1fa0a54_DEFINED
struct RecGroup0_0_QTuple_Self1_90c6e954c1fa0a54 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    QArray * _1;
    QVal _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_Char_DEFINED
#define QUEST_TYPE_QTuple_Char_DEFINED
struct QTuple_Char {
    QCharSlot _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_dcbdf6382dc91cfd_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_dcbdf6382dc91cfd_DEFINED
struct RecGroup0_0_QTuple_Self1_dcbdf6382dc91cfd {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_QVal_QVal_DEFINED
#define QUEST_TYPE_QTuple_String_QVal_QVal_DEFINED
struct QTuple_String_QVal_QVal {
    QString * _0;
    QVal _1;
    QVal _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_DEFINED
#define QUEST_TYPE_QTuple_String_DEFINED
struct QTuple_String {
    QString * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_RecGroup0__9fecd6bd8d0560c7_DEFINED
#define QUEST_TYPE_QTuple_String_RecGroup0__9fecd6bd8d0560c7_DEFINED
struct QTuple_String_RecGroup0__9fecd6bd8d0560c7 {
    QString * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    QBoolSlot _2;
    QBoolSlot _3;
    QBoolSlot _4;
    QInt _5;
    QInt _6;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_404ac5ec933d6f9a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_404ac5ec933d6f9a_DEFINED
struct RecGroup0_0_QTuple_Strin_404ac5ec933d6f9a {
    QString * _0;
    QTuple_String_RecGroup0__9fecd6bd8d0560c7 * _1;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
    QBoolSlot _3;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _4;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _5;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QTuple_2defab77a8ed6d7e_DEFINED
#define QUEST_TYPE_QTuple_Int_String_QTuple_2defab77a8ed6d7e_DEFINED
struct QTuple_Int_String_QTuple_2defab77a8ed6d7e {
    QInt _0;
    QString * _1;
    QTuple_String_RecGroup0__9fecd6bd8d0560c7 * _2;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _3;
    QBoolSlot _4;
    QBoolSlot _5;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_292506058d609ddf_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_292506058d609ddf_DEFINED
struct RecGroup0_0_QTuple_QArra_292506058d609ddf {
    QArray * _0;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
    QArray * _2;
    QBoolSlot _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_4c9fcfc337ab5d00_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_4c9fcfc337ab5d00_DEFINED
struct RecGroup0_0_QTuple_Self1_4c9fcfc337ab5d00 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_9442c493c2eb72d4_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_9442c493c2eb72d4_DEFINED
struct RecGroup0_0_QTuple_Self1_9442c493c2eb72d4 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_5442f347e79f4686_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_5442f347e79f4686_DEFINED
struct RecGroup0_0_QTuple_Self1_5442f347e79f4686 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_8d3e1e9beeb6ee1c_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_8d3e1e9beeb6ee1c_DEFINED
struct RecGroup0_0_QTuple_Self1_8d3e1e9beeb6ee1c {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    QString * _1;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_R_a2af5c7f10542e7d_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_R_a2af5c7f10542e7d_DEFINED
struct RecGroup0_0_QTuple_Int_R_a2af5c7f10542e7d {
    QInt _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    QArray * _2;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _3;
    QBoolSlot _4;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_bf601c35898af808_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_bf601c35898af808_DEFINED
struct RecGroup0_0_QTuple_Self1_bf601c35898af808 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    QArray * _1;
    QVal _2;
    QVal _3;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_DEFINED
#define QUEST_TYPE_QTuple_Int_DEFINED
struct QTuple_Int {
    QInt _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1729cd97610e699a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1729cd97610e699a_DEFINED
struct RecGroup0_0_QTuple_Self1_1729cd97610e699a {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QVal__d39ed9a9ef8cc829_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QVal__d39ed9a9ef8cc829_DEFINED
struct RecGroup0_0_QTuple_QVal__d39ed9a9ef8cc829 {
    QVal _0;
    QVal _1;
    QVal _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_af93f1124674af68_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_af93f1124674af68_DEFINED
struct RecGroup0_0_QTuple_Self1_af93f1124674af68 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_QTuple_Real_DEFINED
#define QUEST_TYPE_QTuple_Real_DEFINED
struct QTuple_Real {
    QReal _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_41e794d10bccadff_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_41e794d10bccadff_DEFINED
struct RecGroup0_0_QTuple_Int_S_41e794d10bccadff {
    QInt _0;
    QString * _1;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
    QBoolSlot _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_5f2f6206589962c7_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_5f2f6206589962c7_DEFINED
struct RecGroup0_0_QTuple_QArra_5f2f6206589962c7 {
    QArray * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_1ef1355cd90039b3_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_1ef1355cd90039b3_DEFINED
struct RecGroup0_0_QTuple_Self1_1ef1355cd90039b3 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    QString * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_f0d2d683416fe4f3_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_f0d2d683416fe4f3_DEFINED
struct RecGroup0_0_QTuple_Int_S_f0d2d683416fe4f3 {
    QInt _0;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
    QVal _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_a43b007ce5fa2139_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_a43b007ce5fa2139_DEFINED
struct RecGroup0_0_QTuple_Self1_a43b007ce5fa2139 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    QArray * _1;
    QVal _2;
    QVal _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_b9cae57dfcd8dfb9_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_b9cae57dfcd8dfb9_DEFINED
struct RecGroup0_0_QTuple_QArra_b9cae57dfcd8dfb9 {
    QArray * _0;
    QArray * _1;
    QArray * _2;
    QArray * _3;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_f4ba2f17a39323c4_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_f4ba2f17a39323c4_DEFINED
struct RecGroup0_0_QTuple_Self1_f4ba2f17a39323c4 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    QInt _1;
    QVal _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_545c9ab19826e3b4_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_545c9ab19826e3b4_DEFINED
struct RecGroup0_0_QTuple_Self1_545c9ab19826e3b4 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    QArray * _1;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_end_QVal_DEFINED
#define QUEST_TYPE_QTuple_String_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_end_QVal_DEFINED
struct QTuple_String_RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874_end_QVal {
    QString * _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    QVal _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_QTuple_String_RecGroup0__9fecd6bd8d0560c7_end_DEFINED
#define QUEST_TYPE_QTuple_String_QTuple_String_RecGroup0__9fecd6bd8d0560c7_end_DEFINED
struct QTuple_String_QTuple_String_RecGroup0__9fecd6bd8d0560c7_end {
    QString * _0;
    QTuple_String_RecGroup0__9fecd6bd8d0560c7 * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_b74102672eca539f_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_b74102672eca539f_DEFINED
struct RecGroup0_0_QTuple_Self1_b74102672eca539f {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_29525af08806d4a2_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_29525af08806d4a2_DEFINED
struct RecGroup0_0_QTuple_Strin_29525af08806d4a2 {
    QString * _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_21b11b2b126b887b_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_21b11b2b126b887b_DEFINED
struct RecGroup0_0_QTuple_Self1_21b11b2b126b887b {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    QString * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_5de2522f6f01c5ae_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_5de2522f6f01c5ae_DEFINED
struct RecGroup0_0_QTuple_Self1_5de2522f6f01c5ae {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_expr_6b553666e6aa7a2e_DEFINED
#define QUEST_TYPE_RecGroup0_0_QOption_expr_6b553666e6aa7a2e_DEFINED
struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e {
    int64_t tag;
    union {
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprApp_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QArray * _1;
        } qo_exprApp;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprArray_payload {
            QArray * _0;
        } qo_exprArray;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprArrayRep_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
        } qo_exprArrayRep;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprAssign_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
        } qo_exprAssign;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprAuto_payload {
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _0;
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
        } qo_exprAuto;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprBlock_payload {
            QArray * _0;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
        } qo_exprBlock;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprBool_payload {
            QBoolSlot _0;
        } qo_exprBool;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprCase_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QArray * _1;
            QVal _2;
        } qo_exprCase;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprChar_payload {
            QCharSlot _0;
        } qo_exprChar;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprDerefCell_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
        } qo_exprDerefCell;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprException_payload {
            QString * _0;
            QVal _1;
            QVal _2;
        } qo_exprException;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprExternal_payload {
            QString * _0;
        } qo_exprExternal;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprFor_payload {
            QString * _0;
            QTuple_String_RecGroup0__9fecd6bd8d0560c7 * _1;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
            QBoolSlot _3;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _4;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _5;
        } qo_exprFor;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprFun_payload {
            QArray * _0;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
            QArray * _2;
            QBoolSlot _3;
        } qo_exprFun;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprIf_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
        } qo_exprIf;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprIndex_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
        } qo_exprIndex;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprIndexAssign_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
        } qo_exprIndexAssign;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprIndexRef_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
        } qo_exprIndexRef;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprInfix_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QString * _1;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
        } qo_exprInfix;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprInspect_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QArray * _1;
            QVal _2;
            QVal _3;
        } qo_exprInspect;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprInt_payload {
            QInt _0;
        } qo_exprInt;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprLoop_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
        } qo_exprLoop;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprOption_payload {
            QVal _0;
            QVal _1;
            QVal _2;
        } qo_exprOption;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprRaise_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QVal _1;
        } qo_exprRaise;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprReal_payload {
            QReal _0;
        } qo_exprReal;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprRecord_payload {
            QArray * _0;
        } qo_exprRecord;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprSelect_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QString * _1;
        } qo_exprSelect;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprSelectRef_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QString * _1;
        } qo_exprSelectRef;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprString_payload {
            QString * _0;
        } qo_exprString;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprTry_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QArray * _1;
            QVal _2;
            QVal _3;
        } qo_exprTry;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprTuple_payload {
            QArray * _0;
            QArray * _1;
            QArray * _2;
            QArray * _3;
        } qo_exprTuple;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprTupleSelectRef_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QInt _1;
            QVal _2;
        } qo_exprTupleSelectRef;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprTypeApp_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QArray * _1;
        } qo_exprTypeApp;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprTypeWitness_payload {
            QString * _0;
            RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
            QVal _2;
        } qo_exprTypeWitness;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprVar_payload {
            QString * _0;
            QTuple_String_RecGroup0__9fecd6bd8d0560c7 * _1;
        } qo_exprVar;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprVarCell_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
        } qo_exprVarCell;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprVariant_payload {
            QString * _0;
            QVal _1;
        } qo_exprVariant;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprVariantAssert_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QString * _1;
        } qo_exprVariantAssert;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprVariantCheck_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            QString * _1;
        } qo_exprVariantCheck;
        struct RecGroup0_0_QOption_expr_6b553666e6aa7a2e_exprWhile_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _1;
        } qo_exprWhile;
    } u;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_R_b23be0789f25d50c_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_R_b23be0789f25d50c_DEFINED
struct RecGroup0_0_QTuple_Int_R_b23be0789f25d50c {
    QInt _0;
    RecGroup0_0_QTuple_Int_Q_1ac3f974e02e8874 * _1;
    RecGroup0_0_QOption_expr_6b553666e6aa7a2e * _2;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self1_b9a1bb02074204e6_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self1_b9a1bb02074204e6_DEFINED
struct RecGroup0_0_QTuple_Self1_b9a1bb02074204e6 {
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_QArray_String_String_QVal_QVal_QVal_QVal_DEFINED
#define QUEST_TYPE_QTuple_Int_QArray_String_String_QVal_QVal_QVal_QVal_DEFINED
struct QTuple_Int_QArray_String_String_QVal_QVal_QVal_QVal {
    QInt _0;
    QArray * _1;
    QString * _2;
    QVal _3;
    QVal _4;
    QVal _5;
    QVal _6;
};
#endif
#ifndef QUEST_TYPE_QTuple_QArray_QTuple_Int_d79d7cafddc41222_DEFINED
#define QUEST_TYPE_QTuple_QArray_QTuple_Int_d79d7cafddc41222_DEFINED
struct QTuple_QArray_QTuple_Int_d79d7cafddc41222 {
    QArray * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_e99580a84de8c322_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_e99580a84de8c322_DEFINED
struct RecGroup0_0_QTuple_Strin_e99580a84de8c322 {
    QString * _0;
    QArray * _1;
    Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal * _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_Int_RecGro_69ac95750816981a_DEFINED
#define QUEST_TYPE_QTuple_String_Int_RecGro_69ac95750816981a_DEFINED
struct QTuple_String_Int_RecGro_69ac95750816981a {
    QString * _0;
    QInt _1;
    RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5 * _2;
    QVal _3;
};
#endif
#ifndef QUEST_TYPE_QTuple_Int_String_QTuple_String_Int_RecGro_69ac95750816981a_end_DEFINED
#define QUEST_TYPE_QTuple_Int_String_QTuple_String_Int_RecGro_69ac95750816981a_end_DEFINED
struct QTuple_Int_String_QTuple_String_Int_RecGro_69ac95750816981a_end {
    QInt _0;
    QString * _1;
    QTuple_String_Int_RecGro_69ac95750816981a * _2;
};
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_Int_String_4f1b426d41f532f7_DEFINED
#define QUEST_TYPE_QTuple_QTuple_Int_String_4f1b426d41f532f7_DEFINED
struct QTuple_QTuple_Int_String_4f1b426d41f532f7 {
    QTuple_Int_String_QTuple_String_Int_RecGro_69ac95750816981a_end * _0;
};
#endif
#ifndef QUEST_TYPE_QTuple_QArray_QTuple_Int_String_9736f65ace83b7a1_DEFINED
#define QUEST_TYPE_QTuple_QArray_QTuple_Int_String_9736f65ace83b7a1_DEFINED
struct QTuple_QArray_QTuple_Int_String_9736f65ace83b7a1 {
    QArray * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_S_7770364417349390_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_S_7770364417349390_DEFINED
struct RecGroup0_0_QTuple_Int_S_7770364417349390 {
    QInt _0;
    QString * _1;
    RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _2;
    QTuple_String_RecGroup0__9fecd6bd8d0560c7 * _3;
    QBoolSlot _4;
    QBoolSlot _5;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Self3_74d42ac4be0de68a_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Self3_74d42ac4be0de68a_DEFINED
struct RecGroup0_0_QTuple_Self3_74d42ac4be0de68a {
    RecGroup0_0_QTuple_Int_S_7770364417349390 * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_QArra_41b6ed391d41002d_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_QArra_41b6ed391d41002d_DEFINED
struct RecGroup0_0_QTuple_QArra_41b6ed391d41002d {
    QArray * _0;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Strin_7fa1ef5f199aee5d_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Strin_7fa1ef5f199aee5d_DEFINED
struct RecGroup0_0_QTuple_Strin_7fa1ef5f199aee5d {
    QString * _0;
    QString * _1;
    QArray * _2;
    Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal * _3;
    QVal _4;
    QBoolSlot _5;
    QVal _6;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_DEFINED
#define QUEST_TYPE_RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_DEFINED
struct RecGroup0_0_QOption_bind_8d5ead5468e5fe9f {
    int64_t tag;
    union {
        struct RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_bindDefKind_payload {
            QString * _0;
            QTuple_String_Int_RecGroup0_0_QTuple_Int_Q_ec9f82cf5c45c8e5_end * _1;
        } qo_bindDefKind;
        struct RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_bindExprStmt_payload {
            RecGroup0_0_QTuple_Int_R_b23be0789f25d50c * _0;
        } qo_bindExprStmt;
        struct RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_bindImport_payload {
            QArray * _0;
        } qo_bindImport;
        struct RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_bindInterface_payload {
            QString * _0;
            QArray * _1;
            Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal * _2;
        } qo_bindInterface;
        struct RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_bindLetType_payload {
            QTuple_Int_String_QTuple_String_Int_RecGro_69ac95750816981a_end * _0;
        } qo_bindLetType;
        struct RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_bindLetTypeGroup_payload {
            QArray * _0;
        } qo_bindLetTypeGroup;
        struct RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_bindLetValue_payload {
            RecGroup0_0_QTuple_Int_S_7770364417349390 * _0;
        } qo_bindLetValue;
        struct RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_bindLetValueGroup_payload {
            QArray * _0;
        } qo_bindLetValueGroup;
        struct RecGroup0_0_QOption_bind_8d5ead5468e5fe9f_bindModule_payload {
            QString * _0;
            QString * _1;
            QArray * _2;
            Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal * _3;
            QVal _4;
            QBoolSlot _5;
            QVal _6;
        } qo_bindModule;
    } u;
};
#endif
#ifndef QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_4b4982d3068c01ea_DEFINED
#define QUEST_TYPE_RecGroup0_0_QTuple_Int_Q_4b4982d3068c01ea_DEFINED
struct RecGroup0_0_QTuple_Int_Q_4b4982d3068c01ea {
    QInt _0;
    RecGroup0_0_QOption_bind_8d5ead5468e5fe9f * _1;
};
#endif
#ifndef QUEST_TYPE_QTuple_QTuple_QVal_end_QVal_DEFINED
#define QUEST_TYPE_QTuple_QTuple_QVal_end_QVal_DEFINED
struct QTuple_QTuple_QVal_end_QVal {
    QTuple_QVal * _0;
    QVal _1;
};
#endif
#ifndef QUEST_TYPE_QTuple_String_Rec0_QTupl_4ef84ee83c51c074_DEFINED
#define QUEST_TYPE_QTuple_String_Rec0_QTupl_4ef84ee83c51c074_DEFINED
struct QTuple_String_Rec0_QTupl_4ef84ee83c51c074 {
    QString * _0;
    Rec0_QTuple_QVal_String_QVal_Bool_QVal_QVal_QVal_QVal_QVal_QVal * _1;
};
#endif
typedef QTuple_QArray_String_QVal_String * quest_type_questlang__modules__Graph_Roots;
typedef QTuple_QOption_interface_d389162375b8ce53 * quest_type_questlang__modules__Graph_Resolved;
typedef QTuple_QVal * quest_type_questlang__modules__Graph_Resolver;
typedef QTuple_String_String_String * quest_type_questlang__modules__Graph_ModuleArtifacts;
typedef QTuple_QOption_interface_07fbde0d9fbdd87d * quest_type_questlang__modules__Graph_Unit;
typedef QTuple_QTuple_QVal_end_QVal * quest_type_questlang__modules__Graph_UnitGraph;
typedef QTuple_String_Rec0_QTupl_4ef84ee83c51c074 * quest_type_questlang__modules__Graph_NamedScope;
typedef QArray * quest_type_questlang__modules__Graph_Snapshot;
typedef QTuple_QArray_String_QVal_String * (*quest_sig_questlang__modules__Graph_rootsOf)(QArray * searchPaths, QVal programDir);
typedef QString * (*quest_sig_questlang__modules__Graph_canonicalName)(QTuple_QOption_interface_d389162375b8ce53 * r);
typedef QString * (*quest_sig_questlang__modules__Graph_interfaceName)(QTuple_QOption_interface_d389162375b8ce53 * r);
typedef QString * (*quest_sig_questlang__modules__Graph_artifactName)(QTuple_QOption_interface_d389162375b8ce53 * r);
typedef QVal (*quest_sig_questlang__modules__Graph_freshInterfaceQi)(QTuple_QOption_interface_d389162375b8ce53 * r);
typedef QTuple_QVal * (*quest_sig_questlang__modules__Graph_newResolver)(void);
typedef QTuple_QOption_interface_d389162375b8ce53 * (*quest_sig_questlang__modules__Graph_resolveInterface)(QTuple_QVal * res, QString * path, QVal fromDir, QTuple_QArray_String_QVal_String * roots);
typedef QTuple_QOption_interface_d389162375b8ce53 * (*quest_sig_questlang__modules__Graph_resolveModule)(QTuple_QVal * res, QString * path, QVal fromDir, QTuple_QArray_String_QVal_String * roots);
typedef QTuple_QOption_interface_d389162375b8ce53 * (*quest_sig_questlang__modules__Graph_resolveFile)(QTuple_QVal * res, QString * file, QTuple_QArray_String_QVal_String * roots);
typedef QVal (*quest_sig_questlang__modules__Graph_interfaceSource)(QTuple_QVal * res, QString * path, QVal fromDir, QArray * searchPaths);
typedef QArray * (*quest_sig_questlang__modules__Graph_interfaceDependencies)(QTuple_QVal * res, QString * source, QArray * searchPaths);
typedef QArray * (*quest_sig_questlang__modules__Graph_interfaceImportPaths)(QString * source);
typedef QString * (*quest_sig_questlang__modules__Graph_unitArtifactDir)(QString * buildDir, QString * canonicalName);
typedef QString * (*quest_sig_questlang__modules__Graph_artifactStem)(QString * canonicalName);
typedef QString * (*quest_sig_questlang__modules__Graph_interfaceQiFile)(QString * buildDir, QString * canonicalName);
typedef QTuple_String_String_String * (*quest_sig_questlang__modules__Graph_artifactsIn)(QString * directory, QString * stem);
typedef QTuple_String_String_String * (*quest_sig_questlang__modules__Graph_moduleArtifacts)(QString * buildDir, QString * canonicalName);
typedef QTuple_QTuple_QVal_end_QVal * (*quest_sig_questlang__modules__Graph_newGraph)(void);
typedef QTuple_QTuple_QVal_end_QVal * (*quest_sig_questlang__modules__Graph_newGraphWith)(QTuple_QVal * res);
typedef QTuple_QOption_interface_07fbde0d9fbdd87d * (*quest_sig_questlang__modules__Graph_unit)(QTuple_QTuple_QVal_end_QVal * g, QOption_interfaceUnit_moduleUnit_programUnit * kind, QString * canonicalName);
typedef QVal (*quest_sig_questlang__modules__Graph_find)(QTuple_QTuple_QVal_end_QVal * g, QOption_interfaceUnit_moduleUnit_programUnit * kind, QString * canonicalName);
typedef QVal (*quest_sig_questlang__modules__Graph_interfaceScope)(QTuple_QTuple_QVal_end_QVal * g, QString * canonicalName);
typedef QVal (*quest_sig_questlang__modules__Graph_typedModule)(QTuple_QTuple_QVal_end_QVal * g, QString * canonicalName);
typedef QBool (*quest_sig_questlang__modules__Graph_isPrecompiled)(QTuple_QTuple_QVal_end_QVal * g, QString * name);
typedef QArray * (*quest_sig_questlang__modules__Graph_interfaceScopes)(QTuple_QTuple_QVal_end_QVal * g);
typedef QArray * (*quest_sig_questlang__modules__Graph_exportScopes)(QTuple_QTuple_QVal_end_QVal * g);
typedef void (*quest_sig_questlang__modules__Graph_adopt)(QTuple_QTuple_QVal_end_QVal * g, QArray * interfaceScopes, QArray * exportScopes);
typedef void (*quest_sig_questlang__modules__Graph_newSession)(QTuple_QTuple_QVal_end_QVal * g);
typedef QArray * (*quest_sig_questlang__modules__Graph_snapshot)(QTuple_QTuple_QVal_end_QVal * g);
typedef void (*quest_sig_questlang__modules__Graph_restore)(QTuple_QTuple_QVal_end_QVal * g, QArray * snap);
#ifdef __cplusplus
}
#endif
#endif
