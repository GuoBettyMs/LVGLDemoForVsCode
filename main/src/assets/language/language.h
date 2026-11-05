/**
 * @file language.h
 * 
 */

#ifndef __LANGUAGE__
#define	__LANGUAGE__

#include <stdint.h>
#include <stdbool.h>
//#define   LAN_LATIN_ONLY


#define   LAN_JAPANESE_EN           //日语
#define   LAN_CHINAC_EN             //简体中文
#define   LAN_CHINAF_EN             //繁体中文
#define   LAN_ENGLISH_EN            //英文
#define   LAN_GERMAN_EN             //德语
#define   LAN_FRENCH_EN             //法语
#define   LAN_SPAIN_EN              //西班牙语
#define   LAN_RUSSIA_EN              //俄语
// #define   LAN_ITALIAN_EN            //       

enum LanguageFlg_t
{
    LANGUAGE_ENABLE_FLG_EN = (1 << 0),
    LANGUAGE_ENABLE_FLG_CN = (1 << 1),
    LANGUAGE_ENABLE_FLG_FCN = (1 << 2),
    LANGUAGE_ENABLE_FLG_JPN = (1 << 3),
    LANGUAGE_ENABLE_FLG_GER = (1 << 4),
    LANGUAGE_ENABLE_FLG_FRE = (1 << 5),
    LANGUAGE_ENABLE_FLG_SPA = (1 << 6),
    LANGUAGE_ENABLE_FLG_RUS = (1 << 7),
    LANGUAGE_ENABLE_FLG_ITA = (1 << 8),
};

enum Language_TypeDef
{
	LANGUAGE_EN = 0,
    LANGUAGE_CN,
    LANGUAGE_FCN,
    LANGUAGE_JPN,
    LANGUAGE_GER,
    LANGUAGE_FRE,
    LANGUAGE_SPA,
    LANGUAGE_RUS,
	LANGUAGE_ITA,
	LANGUAGE_MAX,
};

typedef enum
{
    #define STR_ID
    #include "str_define.h"
}LanguageString_t;


extern const char **StringTable[];
const char * GetLanguageString(unsigned int StringId);

#ifdef __cplusplus
 extern "C" {
#endif

void VerifyLanguageSet(void);
uint32_t GetSystemLanguageSupportsFLg(void);
bool SetLanguageSupports(uint32_t LanguageFlg);
uint32_t GetLanguageSupportsNumbers(void);
uint32_t GetCurLanguageNumbers(void);
uint32_t GetLanguageSupports(void);
	 
/**
* 获取当前语言
*/	 
const uint8_t GetCurrentLanguage();
	 
/**
* 设置当前语言
*/	 
void SetCurrentLanguage(uint8_t lang); 

#ifdef __cplusplus
 }
#endif
 
#endif

