// SPDX-License-Identifier: GPL-3.0-or-later
// Fork (Diablo 2 Couch): StartActivity's few lines, in the fork's six
// languages (en, de, fr, es, zh-Hans, ru; apps/d2d/i18n has the game's).
package gg.warpzone.diablo2_couch;

import java.util.Locale;

final class Text {
    static final int NEED = 0, CHOOSE = 1, COPYING = 2, NOT_FOUND = 3, SPACE = 4, FAILED = 5;

    private static final String[][] LINES = {
        { "en",
          "Diablo 2 Couch plays with your own Diablo II: Lord of Destruction (classic, version 1.14d, or with LODPatch_114d.exe beside it). Choose the folder with its files once; they are copied into the game. Files Warpzone received from your other devices are in Download/Warpzone/diablo2-couch.",
          "Choose the folder",
          "Copying %1$s (%2$d of %3$d)…",
          "That folder has no d2exp.mpq. Choose the folder of Diablo II with the expansion.",
          "Not enough free space: %1$d MB are needed.",
          "Copying failed: %1$s" },
        { "de",
          "Diablo 2 Couch spielt mit deinem eigenen Diablo II: Lord of Destruction (klassisch, Version 1.14d, oder mit LODPatch_114d.exe daneben). Wähle einmal den Ordner mit seinen Dateien; sie werden ins Spiel kopiert. Dateien, die Warpzone von deinen anderen Geräten bekommen hat, liegen in Download/Warpzone/diablo2-couch.",
          "Ordner wählen",
          "Kopiere %1$s (%2$d von %3$d)…",
          "In diesem Ordner ist keine d2exp.mpq. Wähle den Ordner von Diablo II mit der Erweiterung.",
          "Nicht genug freier Speicher: %1$d MB werden gebraucht.",
          "Kopieren fehlgeschlagen: %1$s" },
        { "fr",
          "Diablo 2 Couch se joue avec votre propre Diablo II: Lord of Destruction (classique, version 1.14d, ou avec LODPatch_114d.exe à côté). Choisissez une fois le dossier de ses fichiers ; ils sont copiés dans le jeu. Les fichiers que Warpzone a reçus de vos autres appareils sont dans Download/Warpzone/diablo2-couch.",
          "Choisir le dossier",
          "Copie de %1$s (%2$d sur %3$d)…",
          "Ce dossier ne contient pas de d2exp.mpq. Choisissez le dossier de Diablo II avec l'extension.",
          "Espace libre insuffisant : %1$d Mo nécessaires.",
          "La copie a échoué : %1$s" },
        { "es",
          "Diablo 2 Couch se juega con tu propio Diablo II: Lord of Destruction (clásico, versión 1.14d, o con LODPatch_114d.exe al lado). Elige una vez la carpeta con sus archivos; se copian al juego. Los archivos que Warpzone recibió de tus otros dispositivos están en Download/Warpzone/diablo2-couch.",
          "Elegir la carpeta",
          "Copiando %1$s (%2$d de %3$d)…",
          "Esa carpeta no tiene d2exp.mpq. Elige la carpeta de Diablo II con la expansión.",
          "No hay espacio libre suficiente: se necesitan %1$d MB.",
          "La copia falló: %1$s" },
        { "zh",
          "Diablo 2 Couch 使用你自己的 Diablo II: Lord of Destruction（经典版，1.14d 版本，或旁边放有 LODPatch_114d.exe）。请选择一次包含其文件的文件夹，文件会被复制到游戏中。Warpzone 从你的其他设备收到的文件位于 Download/Warpzone/diablo2-couch。",
          "选择文件夹",
          "正在复制 %1$s（第 %2$d 个，共 %3$d 个）…",
          "该文件夹中没有 d2exp.mpq。请选择包含资料片的 Diablo II 文件夹。",
          "可用空间不足：需要 %1$d MB。",
          "复制失败：%1$s" },
        { "ru",
          "Diablo 2 Couch работает с вашей собственной Diablo II: Lord of Destruction (классика, версия 1.14d или с LODPatch_114d.exe рядом). Один раз выберите папку с её файлами — они будут скопированы в игру. Файлы, которые Warpzone получил с ваших других устройств, лежат в Download/Warpzone/diablo2-couch.",
          "Выбрать папку",
          "Копирование %1$s (%2$d из %3$d)…",
          "В этой папке нет d2exp.mpq. Выберите папку Diablo II с дополнением.",
          "Недостаточно свободного места: нужно %1$d МБ.",
          "Не удалось скопировать: %1$s" },
    };

    static String get(int line) {
        String language = Locale.getDefault().getLanguage();
        for (String[] lines : LINES) if (lines[0].equals(language)) return lines[line + 1];
        return LINES[0][line + 1];
    }

    private Text() {}
}
