
#ifdef STR_ID
    #undef LANGUAGE_STR_DEF
    #define LANGUAGE_STR_DEF(id, strCN,strEn,strFCN,strJPN,strGER,strFRE,strSPA,strRUS)   id
#endif

#ifdef STR_EN
    #undef LANGUAGE_STR_DEF
    #define LANGUAGE_STR_DEF(id, strCN,strEn,strFCN,strJPN,strGER,strFRE,strSPA,strRUS)   strEn
#endif

#ifdef STR_CN
    #undef LANGUAGE_STR_DEF
    #define LANGUAGE_STR_DEF(id, strCN,strEn,strFCN,strJPN,strGER,strFRE,strSPA,strRUS)   strCN
#endif

#ifdef STR_FCN
    #undef LANGUAGE_STR_DEF
    #define LANGUAGE_STR_DEF(id, strCN,strEn,strFCN,strJPN,strGER,strFRE,strSPA,strRUS)   strFCN
#endif

#ifdef STR_JPN
    #undef LANGUAGE_STR_DEF
    #define LANGUAGE_STR_DEF(id, strCN,strEn,strFCN,strJPN,strGER,strFRE,strSPA,strRUS)   strJPN
#endif

#ifdef STR_GER
    #undef LANGUAGE_STR_DEF
    #define LANGUAGE_STR_DEF(id, strCN,strEn,strFCN,strJPN,strGER,strFRE,strSPA,strRUS)   strGER
#endif

#ifdef STR_FRE
    #undef LANGUAGE_STR_DEF
    #define LANGUAGE_STR_DEF(id, strCN,strEn,strFCN,strJPN,strGER,strFRE,strSPA,strRUS)   strFRE
#endif

#ifdef STR_SPA
    #undef LANGUAGE_STR_DEF
    #define LANGUAGE_STR_DEF(id, strCN,strEn,strFCN,strJPN,strGER,strFRE,strSPA,strRUS)   strSPA
#endif

#ifdef STR_RUS
    #undef LANGUAGE_STR_DEF
    #define LANGUAGE_STR_DEF(id, strCN,strEn,strFCN,strJPN,strGER,strFRE,strSPA,strRUS)   strRUS
#endif



/* ------------------------------------------------------------------ */
/*         LVGL Font Converter                                          */
/* ------------------------------------------------------------------ */
// Range：
// 32,40,41,44,45,46,47,48-57,58,65-90,97-122,37,176,937,8710,0x00A0-0x00FF,0x0152-0x0153,0x0400-0x04FF,0x3040-0x309F
// Symbols：
// 菜,单,声,音,锁,屏,解,开,始,暂,停,任,务,电,池,类,型,流,设,置,结,束,条,件,充,放,容,量,限,制,返,回,系,统,背,光,亮,度,信,息,记,忆,自,动,熄,激,活,检,恢,复,出,厂,扩,功,率,语,言,循,
// 环,次,数,低,中,高,关,闭,重,全,局,通,道,存,储,分,析,待,机,销,毁,完,成,警,告,错,误,确,认,接,反,过,热,保,护,超,时,未,知,秒,止,是,否,正,在,请,勿,连,显,示,继,续,输,入,范,围,日,本,简,
// 文,启,繁,體,画面解除一時停止種類電流設定終了条件充放容量制限戻音情報自動有効化己診断荷力言語回数低中高単発繰返全体存破棄分析完警告確認違逆続過熱護不明秒失敗表機能作範囲外圧聲鎖螢幕暫
// 統關開啟用檢復廠資訊務電類動工作結條環銷毀數选择システムバックライトオフオープンテストサウンドロタリ'請連迴圈顯繼續輸壓圍!?セル

// !"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\]^_`abcdefghijklmnopqrstuvwxyz{|}~Ω℃Δ·
//简体中文
//繁體中文
//日本語
//Deutsch
//Français
//Español
//Pусский
//老化测试



// LANGUAGE_STR_DEF(STR_SEC,                   "秒",       "s",                                   "秒",                  "秒",                                                 "s",                                                          "s",                                                                          "s", "s"),
// LANGUAGE_STR_DEF(STR_STOP,                     "停止",                      "Stop",                    "停止",                             "停止",                                                 "Stopp",                                                             "Arrêt",                                                                             "Parar",                   "Стоп"),
// LANGUAGE_STR_DEF(STR_YES,                      "是",                        "Yes",                                          "是",                               "はい",                                                 "Ja",                                                                "Oui",                                                                               "Si",                     "Да"),
// LANGUAGE_STR_DEF(STR_NO,                       "否",                        "No",                                           "否",                               "いいえ",                                               "Nein",                                                              "Non",                                                                               "No",                    "Нет"),
// LANGUAGE_STR_DEF(STR_SELF_TEST_ERROR,          "自检失败",                   "Self-check failed!",                          "自檢失敗!",                        "セルフテスト失敗!",                                    "Selbstdiagnose fehlgeschlagen!",                                    "Auto diagnostique erreur!",                                                         "AutoTest fallido!",  "Самопроверка не прошла!"),
LANGUAGE_STR_DEF(STR_SELFTEST_ING,             "正在自检,请勿连接电池.",     "Self-checking\nDo not connect the battery.",  "自檢中,請勿連接電池",              "セルフテスト中、バッテリ\nーを接続しないでください",   "Selbstdiagnose läuft,bitte\nden Akku nicht anschließen",            "Verification ne pas connecter\nl'accumulateur",                                     "AutoTest en curso NO conecte\n la bateria", "Идет самопроверка, \nне присоединяйте батарею"),
// LANGUAGE_STR_DEF(STR_AUTOCHG,               "自动充电",                     "Auto Charge",                                 "自動充電",                         "自動充電",                                       "auto Laden",                                                     "Autocharge",                                                                "Carga automática",    "Автоматический заряд"),
// LANGUAGE_STR_DEF(STR_CYCLEDISP,             "循环显示",                  "Cycle Display",                                 "迴圈顯示",                         "サイクル表示",                                       "Zyklusanzeige",                                                     "Affichage du cycle",                                                                "Pantalla de ciclo",    "Показать цикл"),
// LANGUAGE_STR_DEF(STR_LIMITWARN,             "电池容量限制保护\n是否继续充电?", "Battery capacity limit protection\ncontinue charging?", "電池容量限制保護\n是否繼續充電?",  "容量制限機能が作動しました\n充電を続けますか?", "Batteriekapazitätsbegrenzungsschutz\nLaden fortsetzen?", "Protection de limite de capacité de batterie\ncontinuer à charger?", "Protección de límite de capacidad de la batería\n¿continúa la carga?",    "Защита по ограничению \nемкости заряда батареи. \nПродолжить?"),
// LANGUAGE_STR_DEF(STR_INPUTWARN,             "输入电压超出范围",                  "Input voltage out of range",                                 "輸入電壓超出範圍",                         "範囲外の入力電圧",                                       "Eingangsspannung außerhalb \ndes Bereichs",                                                     "Tension d'entrée hors plage",                                                                "Voltaje de entrada está \nfuera de rango",  "Входное напряжение \nвне диапазона"),


LANGUAGE_STR_DEF(STR_MENU,              "菜单",             "Menu",                     "選單",             "メニュー",         "Menü",                     "Menu",                     "Menú",                     "Меню"),
LANGUAGE_STR_DEF(STR_SOUND,             "声音",             "Sound",                    "聲音",             "サウンド",         "Ton",                      "Son",                      "Sonido",                   "Звук"),
// LANGUAGE_STR_DEF(STR_LOCK,              "锁屏",             "Lock",                     "鎖定螢幕",         "画面ロック",       "Bildschirm sperren",       "Verrouiller l'écran",      "Bloquear pantalla",        "Заблокировать экран"),
// LANGUAGE_STR_DEF(STR_UNLOCK,            "解锁",             "Unlock",                   "解鎖",             "ロック解除",       "Entsperren",               "Déverrouiller",            "Desbloquear",              "Разблокировать"),
LANGUAGE_STR_DEF(STR_LOCK,              "锁屏",             "Lock",                     "鎖定螢幕",         "画面ロック",       "Sperren",                  "Verrouiller",               "Bloquear",                "Блокировать"),
LANGUAGE_STR_DEF(STR_UNLOCK,            "解锁",             "Unlock",                   "解鎖",             "ロック解除",       "Entsperren",               "Déverrouiller",            "Desbloquear",              "Разблокировать"),
// LANGUAGE_STR_DEF(STR_START,             "开始",             "Start",                    "開始",             "スタート",         "Vorgang starten",          "Commencer la tache",       "Empezar",                  "Запустить задание"),
LANGUAGE_STR_DEF(STR_START,             "开始",             "Start",                    "開始",             "スタート",         "Starten",                  "Démarrer",                 "Empezar",                  "Запустить"),
LANGUAGE_STR_DEF(STR_PAUSE,             "暂停",             "Pause",                    "暫停",             "一時停止",         "Pause",                    "Pause",                    "Pausa",                    "Пауза"),

LANGUAGE_STR_DEF(STR_TASK,              "任务",             "TASK",                     "任務",             "タスク",           "Aufgabe",                  "Tâche",                    "Tarea",                    "Задача"),
LANGUAGE_STR_DEF(STR_BATTERY,           "电池类型",         "Battery Type",             "電池類型",         "バッテリー種類",   "Akku Typ",                 "Type d'accu",              "Bateria",                  "Тип батареи"),
LANGUAGE_STR_DEF(STR_CURRENT_SET,       "电流设置",         "Current",                  "電流設定",         "電流設定",         "Strom Einstellung",        "Réglage du courant",       "Corriente",                "Текущие установки"),
LANGUAGE_STR_DEF(STR_TASK_SETING,       "任务选择",         "Task",                     "工作設定",         "タスク設定",       "Vorgang wählen",           "Travail",                  "Trabajo",                  "задача"),
// LANGUAGE_STR_DEF(STR_CONDITION,         "结束条件",         "Condition",                "結束條件",         "終了条件",         "Endbedingung",             "Condition de fin",         "Condición de finalización","Условие завершения"),
LANGUAGE_STR_DEF(STR_CONDITION,         "结束条件",         "Condition",                "結束條件",         "終了条件",         "Endbedingung",             "Condition de fin",         "Condición de fin",         "Условие завершения"),
LANGUAGE_STR_DEF(STR_CHARGE_CURRENT,    "充电电流",         "Charge",                   "充電電流",         "充電電流",         "Ladestrom",                "Courant de charge",        "Corriente de carga",       "Ток заряда"),
LANGUAGE_STR_DEF(STR_DISCHARGE_CURRENT, "放电电流",         "Discharge",                "放電電流",         "放電電流",         "Entladestrom",             "Courant de décharge",      "Corriente de descarga",    "Ток разряда"),
LANGUAGE_STR_DEF(STR_CAPACITY_LIMIT,    "容量限制",         "Capacity limit",           "容量限制",         "容量制限",         "Kapazitätsgrenze",         "Limite de capacité",       "Límite de capacidad",      "Ограничение емкости"),
LANGUAGE_STR_DEF(STR_START_TASK,        "开始任务",         "Start",                    "開始",             "スタート",         "Vorgang starten",          "Commencer la tache",       "Empezar",                  "Запустить задание"),
LANGUAGE_STR_DEF(STR_BACK,              "返回",             "Back",                     "回上頁",           "戻る",             "Zurück",                   "Arrière",                  "Atras",                    "Возврат"),

// LANGUAGE_STR_DEF(STR_SYS_SETING,        "系统设置",         "Settings",                 "系統設定",         "システム設定",     "Systemeinstellung",        "Paramètres système",       "Ajustes del sistema",      "настройки"),
LANGUAGE_STR_DEF(STR_SYS_SETING,        "系统设置",         "Settings",                 "系統設定",         "システム設定",     "Einstellungen",            "Paramètres",               "Configuración",            "настройки"),
LANGUAGE_STR_DEF(STR_BACKLIGHT,         "背光亮度",         "Backlight",                "背光亮度",         "バックライト",     "LCD-Helligkeit",           "Luminosité",               "Retroiluminacion",         "Подсветка"),
LANGUAGE_STR_DEF(STR_VOLUME,            "音量",             "Buzzer",                   "音量",             "音量",             "Lautstärke",               "Volume",                   "Volumen",                  "Громкость"),
LANGUAGE_STR_DEF(STR_ABOUT,             "系统信息",         "About",                    "系統資訊",         "システム情報",     "Systeminformationen",      "Informations",             "Informacion SO",           "информация"),
LANGUAGE_STR_DEF(STR_TSDK_MRMORY,       "任务记忆",         "Task memory",              "任務記憶",         "タスクメモリ",     "Aufgabenspeicher",         "Mémoire de tâche",         "Memoria de tarea",         "Память заданий"),
LANGUAGE_STR_DEF(STR_AUTO_SCREEN_OFF,   "自动熄屏",         "Auto screen off",          "自動熄屏",         "自動画面オフ",     "Bildschirm automatisch aus","Extinction automatique de l'écran","Apagado automático de pantalla","Автовыключение экрана"),
LANGUAGE_STR_DEF(STR_ACTIVATE_CHARGING, "激活充电",         "Activate charging",        "啟用充電",         "充電を有効化",     "Laden aktivieren",         "Activer la charge",        "Activar carga",            "Активировать зарядку"),
LANGUAGE_STR_DEF(STR_SELFTEST,          "系统自检",         "System self-checking",     "系統自檢",         "自己診断テスト",   "System-Selbstdiagnose",    "Auto-test",                "AutoTest",                 "Самопроверка системы"),
LANGUAGE_STR_DEF(STR_FACT_PARA,         "恢复出厂设置",     "Factory Setting",          "恢復出廠設定",     "出荷時設定",       "Werkseinstellung",         "Réglage d'usine",          "Ajuste de fábrica",        "Заводские установки"),
LANGUAGE_STR_DEF(STR_AcCharge,          "扩容充电",         "Activation Charge",        "擴容充電",         "充電を有効にする", "Aktivierung",              "Charge d'activation",      "Carga de activación",      "Старт зарядки"),
LANGUAGE_STR_DEF(STR_POWERLIMIT,        "功率限制",         "Input Power Limit",        "功率限制",         "電力制限",         "Leistungsgrenze",          "limite de puissance",      "límite de potencia",       "Предел мощности"),
LANGUAGE_STR_DEF(STR_LANGUAGE,          "语言",             "Language",                 "語系",             "言語",             "Sprache",                  "Langue",                   "Idioma",                   "Язык"),
LANGUAGE_STR_DEF(STR_CYCLES,            "循环次数",         "Cycles",                   "循環次數",         "回数",             "Zyklen",                   "Cycles",                   "Ciclos",                   "Циклы"),

LANGUAGE_STR_DEF(STR_LOW,               "低",               "Low",                      "低",               "低い",             "Niedrig",                  "Faible",                   "Bajo",                     "Низкая"),
LANGUAGE_STR_DEF(STR_MID,               "中",               "Middle",                   "中",               "中",               "Mittel",                   "Moyen",                    "Medio",                    "Средняя"),
LANGUAGE_STR_DEF(STR_HIG,               "高",               "High",                     "高",               "高い",             "Hoch",                     "élevé",                    "Alto",                     "Высокая"),
LANGUAGE_STR_DEF(STR_AUTO,              "自动",             "Auto",                     "自動",             "自動",             "Auto.",                    "Auto.",                    "Auto",                     "Auto"),
LANGUAGE_STR_DEF(STR_OFF_VOLUME,        "关",               "Off",                      "關",               "オフ",             "Aus",                      "Désactivé",                "Desactivado",              "Выкл."),
LANGUAGE_STR_DEF(STR_SINGLE,            "单次",             "Single",                   "單次",             "単発",             "Einmalig",                 "Unique",                   "Única",                    "Однократно"),
LANGUAGE_STR_DEF(STR_REPEAT,            "重复",             "Repeat",                   "重複",             "繰り返し",         "Wiederholen",              "Répéter",                  "Repetir",                  "Повтор"),
LANGUAGE_STR_DEF(STR_OVERALL,           "全局",             "Overall",                  "全域",             "全体",             "Global",                   "Global",                   "Global",                   "Глобально"),
LANGUAGE_STR_DEF(STR_MONO,              "单通道",           "Mono",                     "單通道",           "モノラル",         "Mono",                     "Mono",                     "Mono",                     "Моно"),

LANGUAGE_STR_DEF(STR_CHARGE,            "充电",             "Charge",                   "充電",             "充電",             "Laden",                    "Charge",                   "Carga",                    "Заряд"),
LANGUAGE_STR_DEF(STR_STROAGE,           "存储",             "Storage",                  "存放",             "保存",             "Lagern",                   "Stockage",                 "Almacenar",                "Хранение"),
LANGUAGE_STR_DEF(STR_DISCHARGE,         "放电",             "Discharge",                "放電",             "放電",             "Entladen",                 "Décharge",                 "Descarga",                 "Разряд"),
LANGUAGE_STR_DEF(STR_CYCLE,             "循环",             "Cycle",                    "循環",             "じゅんかん",       "Zyklus",                   "Cycle",                    "Ciclo",                    "Цикл"),
LANGUAGE_STR_DEF(STR_ANALYSE,           "分析",             "Analyse",                  "分析",             "分析",             "Analyse",                  "Analyse",                  "Análisis",                 "Анализ"),
LANGUAGE_STR_DEF(STR_ACTIVATION,        "激活",             "Activation",               "啟用",             "有効化",           "Aktivierung",              "Activation",               "Activación",               "Активация"),
LANGUAGE_STR_DEF(STR_STANDBY,           "待机",             "Standby",                  "待機",             "スタンバイ",       "Standby",                  "Veille",                   "En espera",                "Ожидание"),
LANGUAGE_STR_DEF(STR_DESTROY,           "销毁",             "Destroy",                  "銷毀",             "破棄",             "Zerstören",                "Détruire",                 "Destruir",                 "Уничтожить"),

LANGUAGE_STR_DEF(STR_CHARGEING,         "充电中",           "Charging",                 "充電中",           "充電中",           "Lädt",                     "Chargement",               "Cargando",                 "Заряд"),
LANGUAGE_STR_DEF(STR_STATE_ANALYSE,     "分析中",           "Analysing",                "分析中",           "分析中",           "Analyse läuft",            "Analyse en cours",         "Analizando",               "Анализ"),
LANGUAGE_STR_DEF(STR_STATE_ACTIVATE,    "激活中",           "Activating",               "啟用中",           "有効化中",         "Aktivierung läuft",        "Activation en cours",      "Activando",                "Активация"),
LANGUAGE_STR_DEF(STR_STATE_STORAGE,     "存储中 ",          "Storaging",                "儲存中",           "保存中",           "Speicherung läuft",        "Stockage en cours",        "Almacenando",              "Сохранение"),
LANGUAGE_STR_DEF(STR_STATE_CYCLE,       "循环中 ",          "Cycling",                  "循環中",           "サイクル中",       "Zyklus läuft",             "Cycle en cours",           "Ciclando",                 "Цикл"),
LANGUAGE_STR_DEF(STR_STATE_DESTROY,     "销毁中",           "Destroying",               "銷毀中",           "破棄中",           "Zerstörung läuft",         "Destruction en cours",     "Destruyendo",              "Уничтожение"),
LANGUAGE_STR_DEF(STR_FINISH,            "完成",             "Finish",                   "完成",             "完了",             "Fertig",                   "Terminé",                  "Finalizado",               "Завершено"),
LANGUAGE_STR_DEF(STR_CHARGE_COMPELET,   "充电完成",         "Charge Done",              "充電完成",         "充電完了",         "Laden fertig",             "Charge terminée",          "Carga Fin",                "Зарядка завершена"),
LANGUAGE_STR_DEF(STR_STORAGEING,        "存储中",           "Storaging",                "存放模式中",       "ストレージ中",     "Lagerung",                 "Ch. de stockage",          "Alma",                     "В хранилище"),
LANGUAGE_STR_DEF(STR_STORAGE_DONE,      "存储完成",         "Storage Done",             "存放模式完成",     "保存完了",         "Lagern beendet",           "Stockage term.",           "Almacenam. Fin",           "Хранение завершено"),
LANGUAGE_STR_DEF(STR_DISCHARGING,       "放电中",           "Discharging",              "放電中",           "放電中",           "Entladen",                 "Déchargement",             "Descargando",              "Разряд"),
LANGUAGE_STR_DEF(STR_DISCHARGE_COMPELET,"放电完成",         "Dis Done",                 "放電完成",         "放電完了",         "Entladen fertig",          "Déch. terminée",           "Descarga Fin",             "Разрядка завершена"),

LANGUAGE_STR_DEF(STR_ENGLISH,           "English",          "English",                  "English",          "English",          "English",                  "English",                  "English",                  "English"),
LANGUAGE_STR_DEF(STR_DE,                "Deutsch",          "Deutsch",                  "Deutsch",          "Deutsch",          "Deutsch",                  "Deutsch",                  "Deutsch",                  "Deutsch"),
LANGUAGE_STR_DEF(STR_FR,                "Français",         "Français",                 "Français",         "Français",         "Français",                 "Français",                 "Français",                 "Français"),
LANGUAGE_STR_DEF(STR_ES,                "Español",          "Español",                  "Español",          "Español",          "Español",                  "Español",                  "Español",                  "Español"),
LANGUAGE_STR_DEF(STR_PY,                "Русский",          "Русский",                  "Русский",          "Русский",          "Русский",                  "Русский",                  "Русский",                  "Русский"),
LANGUAGE_STR_DEF(STR_JA,                "日本語",           "日本語",                   "日本語",           "日本語",           "日本語",                   "日本語",                   "日本語",                   "日本語"),
LANGUAGE_STR_DEF(STR_CHINESE,           "简体中文",         "简体中文",                 "简体中文",         "简体中文",         "简体中文",                 "简体中文",                 "简体中文",                 "简体中文"),
LANGUAGE_STR_DEF(STR_HK,                "繁體中文",         "繁體中文",                 "繁體中文",         "繁體中文",         "繁體中文",                 "繁體中文",                 "繁體中文",                 "繁體中文"),

LANGUAGE_STR_DEF(STR_LILON,             "Lilon",            "Lilon",                    "Lilon",            "Lilon",            "Lilon",                    "Lilon",                    "Lilon",                    "Lilon"),
LANGUAGE_STR_DEF(STR_LIFE,              "LiFe",             "LiFe",                     "LiFe",             "LiFe",             "LiFe",                     "LiFe",                     "LiFe",                     "LiFe"),
LANGUAGE_STR_DEF(STR_LIHV,              "LiHv",             "LiHv",                     "LiHv",             "LiHv",             "LiHv",                     "LiHv",                     "LiHv",                     "LiHv"),
LANGUAGE_STR_DEF(STR_PB,                "Pb",               "Pb",                       "Pb",               "Pb",               "Pb",                       "Pb",                       "Pb",                       "Pb"),
LANGUAGE_STR_DEF(STR_NIMH,              "NiMH",             "NiMH",                     "NiMH",             "NiMH",             "NiMH",                     "NiMH",                     "NiMH",                     "NiMH"),
LANGUAGE_STR_DEF(STR_NIZN,              "NiZn",             "NiZn",                     "NiZn",             "NiZn",             "NiZn",                     "NiZn",                     "NiZn",                     "NiZn"),
LANGUAGE_STR_DEF(STR_1_5_LILON,         "1.5VLi",           "1.5VLi",                   "1.5VLi",           "1.5VLi",           "1.5VLi",                   "1.5VLi",                   "1.5VLi",                   "1.5VLi"),

LANGUAGE_STR_DEF(STR_OFF,               "关闭",             "Off",                      "關",               "オフ",             "Off",                      "Off",                      "Off",                      "Off"),
LANGUAGE_STR_DEF(STR_ON,                "开启",             "On",                       "開",               "オープン",         "On",                       "On",                       "On",                       "On"),
LANGUAGE_STR_DEF(STR_DIS,               "关闭",             "Disable",                  "關",               "オフ",             "Off",                      "Off",                      "Off",                      "Off"),
LANGUAGE_STR_DEF(STR_EN,                "开启",             "Enable",                   "開",               "オープン",         "On",                       "On",                       "On",                       "On"),

LANGUAGE_STR_DEF(STR_WARNING,           "警告",             "Warning",                  "警告",             "警告",             "Warnhinweis",              "Attention",                "Advertencia",              "Предупреждение"),
LANGUAGE_STR_DEF(STR_ERROR,             "错误",             "Error",                    "錯誤",             "エラー",           "Fehler",                   "Erreur",                   "Error",                    "Ошибка"),
LANGUAGE_STR_DEF(STR_OK,                "确  认",           "Confirm",                  "確 認",            "確 認",            "Bestätigen",               "Confirmer",                "Ok",                       "Подтверждение"),
LANGUAGE_STR_DEF(STR_BAT_TYPE_ERR,      "电池类型错!",      "Battery type wrong!",      "電池類型錯誤!",    "バッテリータイプ違い!","Falscher Akku-Typ!",     "Mauvais type d'accumulateur!","Problema Bateria!",       "Неправильный тип батареи!"),
LANGUAGE_STR_DEF(STR_OUT_INVERT,        "电池接反!",        "Battery polarity connected\nwrong!","電池接反!", "バッテリー逆接続!","Akku ist verpolt\nangeschlossen!","Mauvaise polarité d'un\naccumulateur!","Polaridad de bateria inversa!","Неправильная полярность\nбатареи!"),
LANGUAGE_STR_DEF(STR_TEMP_OVER,         "过热保护!",        "Overheating protection!",  "過熱保護",         "過熱保護!",        "Überhitzungsschutz!",      "Protection surchauffe!",   "Proteccion sobretemperatura!","Защита от перегрева!"),
LANGUAGE_STR_DEF(STR_TIMEOUT,           "任务超时!",        "Task Timeout!",            "工作超時!",        "タスクタイムアウト!","Aufgabe über dem\nZeitlimit!","Délai d'expiration de\nla tâche!","Tiempo maximo de tarea\nalcanzado!","Превышено время выполнения задания!"),
LANGUAGE_STR_DEF(STR_UNKNOWN_ERR,       "未知错误!",        "Unknown Error!",           "未知錯誤",         "不明なエラー!",    "Unbekannter Fehler!",      "Erreur inconnue!",         "Error desconocido!",       "Неизвестная ошибка!"),
LANGUAGE_STR_DEF(STR_BAT_REV,           "电池反接",         "Battery Reverse",          "電池反接",         "接続が逆です",     "Batterie rückwärts",       "Batterie inverse",         "Batería inversa",          "Переполюсовка батареи"),



#undef LANGUAGE_STR_DEF
#undef STR_ID
#undef STR_EN
#undef STR_CN 
#undef STR_FCN
#undef STR_JPN
#undef STR_GER
#undef STR_FRE
#undef STR_SPA
#undef STR_RUS