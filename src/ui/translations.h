#pragma once

#include "../core/settings.h"

// Columns follow Language. Each row must provide all six translations.
namespace ui {
struct Text {
    const char* values[static_cast<size_t>(Language::Count)];
    constexpr Text(const char* en, const char* cn, const char* tw,
                   const char* fr, const char* it, const char* pt)
        : values{en, cn, tw, fr, it, pt} {}

    const char* operator()(Language lang) const {
        return values[lang < Language::Count ? static_cast<size_t>(lang) : 0];
    }
};

constexpr Text settings{"Settings", "设置", "設定", "Réglages", "Impostazioni", "Ajustes"};
constexpr Text items[] = {
    {"Transport", "连接方式", "連線方式", "Connexion", "Connessione", "Conexão"},
    {"Language", "语言", "語言", "Langue", "Lingua", "Idioma"},
    {"BLE host slot", "蓝牙槽位", "藍牙插槽", "Profil BLE", "Profilo BLE", "Perfil BLE"},
    {"Clear pairing", "清除配对", "清除配對", "Effacer les liens", "Elimina legami", "Apagar pares"},
    {"IR remote", "红外遥控", "紅外線遙控", "Télécommande IR", "Telecomando IR", "Controle IR"},
    {"Fn+V dictation", "Fn+V 主机听写", "Fn+V 主機聽寫", "Dictée Fn+V", "Dettatura Fn+V", "Ditado Fn+V"},
    {"USB microphone", "USB 麦克风", "USB 麥克風", "Micro USB", "Microfono USB", "Microfone USB"},
    {"Sensitivity", "灵敏度", "靈敏度", "Sensibilité", "Sensibilità", "Sensibilidade"},
    {"Clutch mode", "离合模式", "離合模式", "Embrayage", "Frizione", "Embreagem"},
    {"Cursor source", "光标控制", "游標控制", "Source du curseur", "Sorgente cursore", "Fonte do cursor"},
    {"Recalibrate tilt", "重新校准", "重新校正", "Recalibrer", "Ricalibra", "Recalibrar"},
    {"Brightness", "亮度", "亮度", "Luminosité", "Luminosità", "Brilho"},
    {"Orientation", "屏幕朝向", "螢幕方向", "Orientation", "Orientamento", "Orientação"},
    {"Device name", "设备名称", "裝置名稱", "Nom de l'appareil", "Nome dispositivo", "Nome do aparelho"},
    {"About", "关于", "關於", "À propos", "Informazioni", "Sobre"},
};
constexpr Text holdMic{"Hold Fn+V to talk", "按住 Fn+V 说话", "按住 Fn+V 說話", "Maintenir Fn+V", "Tieni premuto Fn+V", "Segure Fn+V"};
constexpr Text disabled{"Off", "关闭", "關閉", "Non", "No", "Não"};
constexpr Text irKeys{", / device  ; . key  Enter send  F *", ", / 设备  ; . 按键  Enter 发射  F 收藏", ", / 裝置  ; . 按鍵  Enter 發射  F 收藏", ", / appareil  ; . touche  Enter  F *", ", / device  ; . tasto  Enter  F *", ", / aparelho  ; . tecla  Enter  F *"};
constexpr Text irSearch{"Type to filter", "键入筛选", "輸入篩選", "Filtrer", "Filtra", "Filtrar"};
constexpr Text irLibrary{"Library", "内置", "內建", "Base", "Archivio", "Acervo"};
constexpr Text irDevices{"IR devices", "红外设备", "紅外線裝置", "Appareils IR", "Dispositivi IR", "Aparelhos IR"};
constexpr Text irBrowse{"Browse library", "浏览内置码库", "瀏覽內建碼庫", "Parcourir la base", "Sfoglia archivio", "Abrir acervo"};
constexpr Text irChoose{", / page  ; . select  Enter  F *", ", / 翻页  ; . 选择  Enter 打开  F 收藏", ", / 換頁  ; . 選擇  Enter 開啟  F 收藏", ", / page  ; . choisir  Enter  F *", ", / pagina  ; . scegli  Enter  F *", ", / página  ; . seleção  Enter  F *"};
constexpr Text irNoFavorite{"No favorite", "暂无收藏", "尚無收藏", "Aucun favori", "Nessun preferito", "Sem favorito"};
constexpr Text irSaved{"Saved", "已收藏", "已收藏", "Enregistré", "Salvato", "Salvo"};
constexpr Text irSaveError{"Save failed", "收藏失败", "儲存失敗", "Échec", "Errore", "Falha"};
constexpr Text irFiles{", / page   ; . select   Enter   BS", ", / 翻页   ; . 选择   Enter   BS", ", / 換頁   ; . 選擇   Enter   BS", ", / page  ; . choisir  Enter  BS", ", / pagina  ; . scegli  Enter  BS", ", / página  ; . seleção  Enter  BS"};
constexpr Text irEmpty{"No IR files", "未找到红外文件", "找不到紅外線檔案", "Aucun fichier IR", "Nessun file IR", "Sem arquivos IR"};
constexpr Text irInvalid{"No supported keys", "无可用按键或文件过大", "無可用按鍵或檔案過大", "Aucune touche compatible", "Nessun tasto compatibile", "Nenhuma tecla compatível"};
constexpr Text irSent{"Sent", "已发射", "已發射", "Envoyé", "Inviato", "Enviado"};
constexpr Text languageName{"English", "简体中文", "繁體中文", "Français", "Italiano", "Português"};
constexpr Text automatic{"Auto", "自动", "自動", "Auto", "Auto", "Auto"};
constexpr Text orientations[] = {
    automatic,
    {"Normal", "正向", "正向", "Normal", "Normale", "Normal"},
    {"Flipped", "倒置", "倒置", "Inversé", "Capovolto", "Invertido"},
};
inline const char* voiceName(uint8_t profile, Language lang) {
    switch (profile) {
        case voice::Windows: return "Windows";
        case voice::Mac: return "Mac/Custom";
        case voice::ChromeOS: return "ChromeOS";
        case voice::Android: return "Android";
        case voice::Auto: return automatic(lang);
        default: return disabled(lang);
    }
}
constexpr Text clutch[] = {
    {"Default", "默认", "預設", "Par défaut", "Predefinito", "Padrão"},
    {"Hold to move", "按住移动", "按住移動", "Tenir: bouger", "Tieni: muovi", "Segure: mover"},
    {"Hold to stop", "按住冻结", "按住凍結", "Tenir: arrêt", "Tieni: ferma", "Segure: parar"},
    {"Always on", "始终开启", "永遠開啟", "Toujours actif", "Sempre attivo", "Sempre ativo"},
};
constexpr Text arrows{"Arrows", "方向键", "方向鍵", "Flèches", "Frecce", "Setas"};
constexpr Text change{"Switch link?", "切换连接方式?", "切換連線方式?", "Changer de lien?", "Cambia modalità?", "Mudar conexão?"};
constexpr Text reboot{"Saves settings and restarts.", "将保存设置并重启", "將儲存設定並重新啟動", "Enregistre puis redémarre.", "Salva e riavvia.", "Salva e reinicia."};
constexpr Text clear{"Clear pairing?", "清除配对?", "清除配對?", "Tout effacer?", "Elimina legami?", "Apagar pares?"};
constexpr Text allSlots{"Removes all three BLE pairings.", "将清除全部三个蓝牙槽位的配对", "將清除全部三個藍牙插槽的配對", "Efface les trois profils BLE.", "Elimina tutti e tre i profili BLE.", "Apaga os três perfis BLE."};
constexpr Text bleOnly{"Switch to BLE first.", "请先切换到蓝牙模式", "請先切換至藍牙模式", "Passez d'abord en BLE.", "Passa prima a BLE.", "Mude para BLE primeiro."};
constexpr Text confirm{"Enter: yes   BS: cancel", "Enter 确认   BS 取消", "Enter 確認   BS 取消", "Entrée: oui   BS: annuler", "Invio: sì   BS: annulla", "Enter: sim   BS: cancelar"};
constexpr Text back{"Any key to return", "按任意键返回", "按任意鍵返回", "Une touche pour revenir", "Un tasto per tornare", "Qualquer tecla para voltar"};
constexpr Text storage{"Settings", "设置存储", "設定儲存", "Stockage", "Memoria", "Armazenamento"};
constexpr Text version{"Version", "版本", "版本", "Version", "Versione", "Versão"};

constexpr Text modes[] = {
    {"Keyboard", "键盘", "鍵盤", "Clavier", "Tastiera", "Teclado"},
    {"Mouse", "鼠标", "滑鼠", "Souris", "Mouse", "Mouse"},
    {"Keyboard + Mouse", "键盘和鼠标", "鍵盤與滑鼠", "Clavier + souris", "Tastiera + mouse", "Teclado + mouse"},
};
constexpr Text noImu{"IMU unavailable, using arrows", "传感器不可用，改用方向键", "感測器無法使用，改用方向鍵", "IMU indisponible, mode flèches", "IMU non attiva, uso le frecce", "IMU indisponível, usando setas"};
constexpr Text arrowHint{"; , . / move   j k click   u n scroll", "; , . / 移动  j k 点击  u n 滚动", "; , . / 移動  j k 點擊  u n 捲動", "; , . / bouger  j k clic  u n défiler", "; , . / muovi  j k clic  u n scorri", "; , . / mover  j k clique  u n rolar"};
constexpr Text mouseOnly{"Arrows work in mouse mode only", "方向键仅在鼠标模式下控制光标", "方向鍵僅在滑鼠模式下控制游標", "Flèches en mode souris uniquement", "Frecce solo in modalità mouse", "Setas apenas no modo mouse"};
constexpr Text calibrate{"Calibrating, keep still", "正在校准，请保持静止", "正在校正，請保持靜止", "Calibrage, ne bougez pas", "Calibrazione, non muovere", "Calibrando, mantenha imóvel"};
constexpr Text moving{"Cursor active", "光标可移动", "游標可移動", "Curseur actif", "Cursore attivo", "Cursor ativo"};
constexpr Text held{"Cursor on hold", "光标暂停", "游標暫停", "Curseur en pause", "Cursore fermo", "Cursor parado"};
constexpr Text buttons{", / m click   ; . scroll", ", / m 点击   ; . 滚动", ", / m 點擊   ; . 捲動", ", / m clic   ; . défiler", ", / m clic   ; . scorri", ", / m clique   ; . rolar"};
constexpr Text combo{"Opt + , / m ; .    BtnA: click", "Opt + , / m ; .    BtnA 点击", "Opt + , / m ; .    BtnA 點擊", "Opt + , / m ; .    BtnA: clic", "Opt + , / m ; .    BtnA: clic", "Opt + , / m ; .    BtnA: clique"};
constexpr Text controls{"Fn+Space: mode   Hold BtnA: menu", "Fn+Space 切换模式   长按 BtnA 菜单", "Fn+Space 切換模式   長按 BtnA 選單", "Fn+Space: mode   Tenir BtnA: menu", "Fn+Space: modo   Tieni BtnA: menu", "Fn+Space: modo   Segure BtnA: menu"};
constexpr Text pair{"Pair in host Bluetooth settings", "请在主机蓝牙设置中配对", "請在主機藍牙設定中配對", "Associer via Bluetooth sur l'hôte", "Abbina via Bluetooth sul dispositivo", "Pareie no Bluetooth do dispositivo"};
} // namespace ui
