/**
 * @file language.c
 * @brief 多语言文件
 */


#include "language.h"
#include <stdio.h>

#ifndef NULL
#define NULL 0
#endif

#define StringTableCn                NULL
#define StringTableFCn               NULL
#define StringTableJPN               NULL
#define StringTableGer               NULL
#define StringTableFre               NULL
#define StringTableSpa               NULL
#define StringTableRus               NULL
#define StringTableIta               NULL

typedef struct _sys_para_t
{
	//8Bytes
    // uint8_t 		Volume;             	//音量大小
    // uint8_t 		BKLight;            	//背光
    // uint8_t 		AgeFlg;             	//老化标志
    // uint8_t 		CapacityLimitFlg;   	//智能容量限制
    // uint8_t 		ActivatingChgFlg;		//激活充电标志dpHorizon
    uint8_t 		LaguageIndex;       	//当前语言索引
    // uint8_t 		UserVerifyEnFlg;     	//用户校准
    // uint8_t 		bFactoryCalCompleted;	//工厂校准完成
    // uint8_t 		bSelfTestFinished;		//出产自检是否完成
    // uint8_t			CompeletedTone;			//完成音量
    // //9+1+2+2+2+2 = 18
    // uint8_t 		DevName[DEV_NAME_LEN]; 	//机器名称
    // uint8_t 		Theme;					//用户主题
    // uint8_t   		DefaultPageID[2];		//用户默认ID
    // uint8_t  		CycleTimes[2];			//循环次数
    // uint8_t   		TaskType[2];			//任务类型
    // uint8_t   		BatteryType[2];			//电池类型
    // //4 + 4 + 4 + 4 = 16bytes
    // uint16_t  		TaskVoltage[2];			//电池结束电压
    // uint16_t  		TaskCurrent_mA[2];  	//任务电流
    // uint16_t  		TaskDscCurrent_mA[2];  	//任务电流
    uint16_t 		LanguageEnableFlg;  	//语言使能标志

    // uint8_t 		AutoSwithChannel;		//自动切换通道
    // uint8_t 		ScreenProctoect;    	//屏幕保护
    // uint8_t         EndDeltaV;
    // uint8_t         Reserved1[3];
}SysPara_t;


static const char *StringTableEn[] = {
    #define STR_EN
    #include "str_define.h"
};
//
//简体中文
//
#ifdef LAN_CHINAC_EN
#undef StringTableCn
static const char *StringTableCn[] = {
    #define STR_CN
    #include "str_define.h"
};
#endif

//
//繁体中文
//
#ifdef LAN_CHINAF_EN
#undef StringTableFCn
static const char *StringTableFCn[] = {
    #define STR_FCN
    #include "str_define.h"
};
#endif


//
//日语
//
#ifdef LAN_JAPANESE_EN
#undef StringTableJPN
static const char *StringTableJPN[] = {
    #define STR_JPN
    #include "str_define.h"
};
#endif


//
//德语
//
#ifdef LAN_GERMAN_EN
#undef StringTableGer
static const char *StringTableGer[] = {
    #define STR_GER
    #include "str_define.h"
};
#endif

//
//法语
//
#ifdef LAN_FRENCH_EN
#undef StringTableFre
static const char *StringTableFre[] = {
    #define STR_FRE
    #include "str_define.h"
};
#endif


//
//西班牙语
//
#ifdef LAN_SPAIN_EN
#undef StringTableSpa
static const char *StringTableSpa[] = {
    #define STR_SPA
    #include "str_define.h"
};
#endif

//
//俄语
//
#ifdef LAN_RUSSIA_EN
#undef StringTableRus
static const char *StringTableRus[] = {
    #define STR_RUS
    #include "str_define.h"
};
#endif

//
//意大利语
//
#ifdef LAN_ITALIAN_EN
#undef StringTableIta
static const char *StringTableIta[] = {
    #define STR_ITA
    #include "str_define.h"
};
#endif



const char **StringTable[] =
{
    StringTableEn,
	StringTableCn,
	StringTableFCn,
	StringTableJPN,
    StringTableGer,
    StringTableFre,
    StringTableSpa,
    StringTableRus,
	StringTableIta,
};	

SysPara_t g_GUIPara = {
    .LaguageIndex = LANGUAGE_EN
};
uint8_t ucLaguageIndex = LANGUAGE_EN;

// 设置当前语言
void SetCurrentLanguage(uint8_t lang) {
    if (lang < LANGUAGE_MAX) {
        ucLaguageIndex = lang;
        g_GUIPara.LaguageIndex = lang;
        // VerifyLanguageSet();
    }
}

const uint8_t GetCurrentLanguage() {
    return ucLaguageIndex;
}


const char * GetLanguageString(unsigned int StringId)
{
    const char *pMsg = "";

    if(ucLaguageIndex>= LANGUAGE_MAX)
    {
    	g_GUIPara.LaguageIndex = (uint32_t)LANGUAGE_EN;
    }

    if(g_GUIPara.LaguageIndex < LANGUAGE_MAX)
    {
        if(NULL != StringTable[LANGUAGE_ENABLE_FLG_EN])
        {
            //valild ID
            if(StringId < sizeof(StringTableEn) / sizeof(const char *))
            {
                pMsg = StringTable[g_GUIPara.LaguageIndex][StringId];
            }
        }
    }
    return(pMsg);
}

/**
 * Get the language flag.
 */
uint32_t GetSystemLanguageSupportsFLg(void)
{
    uint32_t LanFlg = 0;

    LanFlg = LANGUAGE_ENABLE_FLG_EN;

#ifdef   LAN_CHINAC_EN           
    LanFlg |= LANGUAGE_ENABLE_FLG_CN;
#endif	

#ifdef   LAN_CHINAF_EN           
    LanFlg |= LANGUAGE_ENABLE_FLG_FCN;
#endif

#ifdef   LAN_JAPANESE_EN           
    LanFlg |= LANGUAGE_ENABLE_FLG_JPN;
#endif

#ifdef   LAN_GERMAN_EN           
    LanFlg |= LANGUAGE_ENABLE_FLG_GER;
#endif
	
#ifdef   LAN_FRENCH_EN           
    LanFlg |= LANGUAGE_ENABLE_FLG_FRE;
#endif
	
#ifdef   LAN_SPAIN_EN           
    LanFlg |= LANGUAGE_ENABLE_FLG_SPA;
#endif
		
#ifdef   LAN_RUSSIA_EN           
    LanFlg |= LANGUAGE_ENABLE_FLG_RUS;
#endif

#ifdef   LAN_ITALIAN_EN           
    LanFlg |= LANGUAGE_ENABLE_FLG_ITA;
#endif	

    return(LanFlg);
}

/**
 * Be sure to confirm this language is legal.
 */
void VerifyLanguageSet(void)
{
    uint32_t i;
    uint32_t EnableLanguageIndex;
    int32_t CurLanguageIndex;

    EnableLanguageIndex = 0;
    CurLanguageIndex = -1;

    for(i=0;i < LANGUAGE_MAX;i++)
    {
        if(g_GUIPara.LanguageEnableFlg & (1 << i))
        {
            EnableLanguageIndex = i;

            if(i == g_GUIPara.LaguageIndex)
            {
                CurLanguageIndex = i;
            }
        }
    }

    if(-1 == CurLanguageIndex)
    {
        if(g_GUIPara.LanguageEnableFlg & LANGUAGE_ENABLE_FLG_EN)
        {
        	g_GUIPara.LaguageIndex = LANGUAGE_EN;
        }
        else
        {
        	g_GUIPara.LaguageIndex = EnableLanguageIndex;
        }
    }
}

/**
 * Get the number of language the device supported.
 */
uint32_t GetCurLanguageNumbers(void)
{
    uint32_t i;
    uint32_t Numbers;

    Numbers = 0;

    for(i=0;i < LANGUAGE_MAX;i++)
    {
        if(g_GUIPara.LanguageEnableFlg & (1 << i))
        {
            Numbers++;
        }
    }

    return(Numbers);
}