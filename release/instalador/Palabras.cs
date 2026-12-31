// Los textos del instalador, en los seis idiomas del juego.
using System.Collections.Generic;

public static class Palabras
{
    public static readonly string[] Codigos = { "en", "ja", "fr", "de", "es", "it" };
    public static readonly string[] Nombres = { "ENGLISH", "日本語", "FRANÇAIS", "DEUTSCH", "ESPAÑOL", "ITALIANO" };
    public static string Actual = "en";
    static readonly Dictionary<string, string[]> todas = new Dictionary<string, string[]>
    {
        { "instalador", new[] { "INSTALLER", "インストーラー", "INSTALLATION", "INSTALLATION", "INSTALADOR", "INSTALLAZIONE" } },
        { "instalando", new[] { "INSTALLING", "インストール中", "INSTALLATION EN COURS", "WIRD INSTALLIERT", "INSTALANDO", "INSTALLAZIONE IN CORSO" } },
        { "idioma", new[] { "Choose the language of the installer and the game.", "インストーラーとゲームの言語を選んでください。", "Choisissez la langue de l'installation et du jeu.", "Wähle die Sprache für Installation und Spiel.", "Elige el idioma del instalador y del juego.", "Scegli la lingua dell'installazione e del gioco." } },
        { "intro", new[] {
            "Welcome!\n\nThis is an unofficial PC port of Sonic Battle, for Game Boy Advance. It doesn't include the game: you need the ROM taken from your own cartridge.\n\nThe installer turns it into a Windows program right here, on your computer. It takes a few minutes.",
            "ようこそ！\n\nゲームボーイアドバンス版 Sonic Battle の非公式 PC 移植です。ゲーム本体は含まれていません。ご自分のカートリッジから取り出した ROM が必要です。\n\nこの PC 上で ROM を Windows 用プログラムに変換します。数分かかります。",
            "Bienvenue !\n\nCeci est un portage PC non officiel de Sonic Battle, sur Game Boy Advance. Le jeu n'est pas inclus : il vous faut la ROM tirée de votre propre cartouche.\n\nL'installation la transforme en programme Windows, ici, sur votre ordinateur. Cela prend quelques minutes.",
            "Willkommen!\n\nDies ist eine inoffizielle PC-Portierung von Sonic Battle für den Game Boy Advance. Das Spiel ist nicht enthalten: Du brauchst das ROM deines eigenen Moduls.\n\nDie Installation macht daraus hier auf deinem Computer ein Windows-Programm. Das dauert einige Minuten.",
            "¡Bienvenido!\n\nEste es un port de PC no oficial de Sonic Battle, de Game Boy Advance. No incluye el juego: necesitas la ROM sacada de tu propio cartucho.\n\nEl instalador la convierte en un programa de Windows aquí mismo, en tu PC. Tarda unos minutos.",
            "Benvenuto!\n\nQuesto è un port PC non ufficiale di Sonic Battle, per Game Boy Advance. Il gioco non è incluso: serve la ROM ricavata dalla tua cartuccia.\n\nL'installazione la trasforma in un programma Windows qui, sul tuo computer. Richiede qualche minuto." } },
        { "elegir", new[] {
            "Add your Sonic Battle ROM.\n\nIt is a .gba file. You can also drop it on this window.\n\nOnly the USA version works.",
            "Sonic Battle の ROM を追加してください。\n\n.gba ファイルです。このウィンドウにドロップすることもできます。\n\n北米版のみ対応しています。",
            "Ajoutez votre ROM de Sonic Battle.\n\nC'est un fichier .gba. Vous pouvez aussi le déposer sur cette fenêtre.\n\nSeule la version américaine fonctionne.",
            "Füge dein ROM von Sonic Battle hinzu.\n\nEs ist eine .gba-Datei. Du kannst sie auch auf dieses Fenster ziehen.\n\nNur die US-Version funktioniert.",
            "Agrega tu ROM de Sonic Battle.\n\nEs un archivo .gba. También puedes soltarlo sobre esta ventana.\n\nSolo funciona la versión de Estados Unidos.",
            "Aggiungi la tua ROM di Sonic Battle.\n\nÈ un file .gba. Puoi anche trascinarlo su questa finestra.\n\nFunziona solo la versione USA." } },
        { "rom", new[] { "GAME ROM", "ゲームの ROM", "ROM DU JEU", "SPIEL-ROM", "ROM DEL JUEGO", "ROM DEL GIOCO" } },
        { "falta", new[] { "Not added yet", "まだ追加されていません", "Pas encore ajoutée", "Noch nicht hinzugefügt", "Todavía sin agregar", "Non ancora aggiunta" } },
        { "leyendo", new[] { "Checking…", "確認中…", "Vérification…", "Wird geprüft…", "Comprobando…", "Controllo…" } },
        { "bien", new[] { "Compatible", "対応しています", "Compatible", "Kompatibel", "Compatible", "Compatibile" } },
        { "mal_archivo", new[] { "This file can't be read as a ROM", "ROM として読み込めません", "Ce fichier n'est pas une ROM lisible", "Diese Datei ist kein lesbares ROM", "Este archivo no se puede leer como ROM", "Questo file non è una ROM leggibile" } },
        { "mal_juego", new[] { "This is another game", "別のゲームです", "C'est un autre jeu", "Das ist ein anderes Spiel", "Es otro juego", "È un altro gioco" } },
        { "mal_region", new[] { "Another region: the USA one is needed", "別の地域版です。北米版が必要です", "Autre région : il faut la version USA", "Andere Region: Die US-Version wird benötigt", "Es de otra región: hace falta la de EE. UU.", "Altra regione: serve la versione USA" } },
        { "mal_copia", new[] { "Modified or damaged copy", "改変または破損したコピーです", "Copie modifiée ou endommagée", "Veränderte oder beschädigte Kopie", "Copia modificada o dañada", "Copia modificata o danneggiata" } },
        { "agregar", new[] { "ADD ROM", "ROM を追加", "AJOUTER LA ROM", "ROM HINZUFÜGEN", "AGREGAR ROM", "AGGIUNGI ROM" } },
        { "donde", new[] {
            "Choose the folder to install to.\n\nIf the port is already there it is updated, and your saves and settings are kept.",
            "インストール先のフォルダーを選んでください。\n\nすでにある場合は更新され、セーブデータと設定は保持されます。",
            "Choisissez le dossier d'installation.\n\nSi le portage y est déjà, il est mis à jour et vos sauvegardes et réglages sont conservés.",
            "Wähle den Installationsordner.\n\nIst die Portierung schon dort, wird sie aktualisiert; Spielstände und Einstellungen bleiben erhalten.",
            "Elige la carpeta donde instalarlo.\n\nSi el port ya está ahí, se actualiza y se conservan tus partidas y ajustes.",
            "Scegli la cartella di installazione.\n\nSe il port è già lì viene aggiornato e salvataggi e impostazioni restano." } },
        { "carpeta", new[] { "FOLDER", "フォルダー", "DOSSIER", "ORDNER", "CARPETA", "CARTELLA" } },
        { "sitio", new[] { "Needs {0} GB while installing; {1} GB free", "インストール中に {0} GB 必要。空き {1} GB", "{0} Go nécessaires pendant l'installation ; {1} Go libres", "Benötigt {0} GB während der Installation; {1} GB frei", "Necesita {0} GB al instalar; hay {1} GB libres", "Servono {0} GB durante l'installazione; {1} GB liberi" } },
        { "mal_carpeta", new[] { "Can't install in this folder", "このフォルダーにはインストールできません", "Installation impossible dans ce dossier", "In diesem Ordner nicht möglich", "No se puede instalar en esta carpeta", "Impossibile installare in questa cartella" } },
        { "sin_sitio", new[] { "Not enough free space", "空き容量が足りません", "Espace libre insuffisant", "Nicht genug freier Speicher", "No hay espacio suficiente", "Spazio libero insufficiente" } },
        { "cambiar", new[] { "CHANGE FOLDER", "フォルダーを変更", "CHANGER DE DOSSIER", "ORDNER ÄNDERN", "CAMBIAR CARPETA", "CAMBIA CARTELLA" } },
        { "super", new[] { "Super Sonic is an extra character. He appears once the story is finished.\n\nTurning him on downloads the sheet by Joe T.E. from its page. You can also save it yourself and add it here.", "スーパーソニックは追加キャラクターです。ストーリーをクリアすると登場します。\n\n有効にすると、Joe T.E. 氏のシートを配布ページからダウンロードします。自分で保存して追加することもできます。", "Super Sonic est un personnage en plus. Il apparaît une fois l'histoire terminée.\n\nL'activer télécharge la planche de Joe T.E. depuis sa page. Vous pouvez aussi l'enregistrer et l'ajouter ici.", "Super Sonic ist eine Zusatzfigur. Er erscheint nach dem Ende der Story.\n\nBeim Einschalten wird das Sheet von Joe T.E. heruntergeladen. Du kannst es auch selbst hinzufügen.", "Super Sonic es un personaje extra. Aparece al terminar la historia.\n\nAl activarlo se descarga la hoja de Joe T.E. desde su página. También puedes guardarla tú y agregarla aquí.", "Super Sonic è un personaggio extra. Appare dopo aver finito la storia.\n\nAttivandolo si scarica il foglio di Joe T.E. dalla sua pagina. Puoi anche salvarlo tu e aggiungerlo qui." } },
        { "super_si", new[] { "TURN ON", "有効", "ACTIVER", "EINSCHALTEN", "ACTIVAR", "ATTIVA" } },
        { "super_no", new[] { "TURN OFF", "無効", "DÉSACTIVER", "AUSSCHALTEN", "DESACTIVAR", "DISATTIVA" } },
        { "sin_super", new[] { "The game will be installed without Super Sonic. You can turn him on later.", "スーパーソニックなしになります。後から有効にできます。", "Le jeu sera sans Super Sonic. Vous pourrez l'activer plus tard.", "Das Spiel kommt ohne Super Sonic. Du kannst ihn später einschalten.", "El juego quedará sin Super Sonic. Puedes activarlo más adelante.", "Il gioco sarà senza Super Sonic. Potrai attivarlo più tardi." } },
        { "hoja", new[] { "SHEET BY JOE T.E.", "Joe T.E. のシート", "PLANCHE DE JOE T.E.", "SHEET VON JOE T.E.", "HOJA DE JOE T.E.", "FOGLIO DI JOE T.E." } },
        { "hoja_ya", new[] { "Already added in this folder", "このフォルダーに追加済み", "Déjà ajoutée dans ce dossier", "In diesem Ordner schon vorhanden", "Ya está agregada en esta carpeta", "Già aggiunto in questa cartella" } },
        { "bajando", new[] { "Downloading…", "ダウンロード中…", "Téléchargement…", "Wird heruntergeladen…", "Descargando…", "Download in corso…" } },
        { "mal_descarga", new[] { "Couldn't download it. Try again or add it yourself", "ダウンロードできません。再試行するか、手動で追加してください", "Téléchargement impossible. Réessayez ou ajoutez-la", "Download fehlgeschlagen. Nochmal oder selbst hinzufügen", "No se pudo descargar. Reintenta o agrégala tú", "Download non riuscito. Riprova o aggiungilo tu" } },
        { "mal_hoja", new[] { "It isn't that sheet, or it was resized or edited", "別のシートか、サイズ変更・編集されています", "Ce n'est pas cette planche, ou elle a été modifiée", "Falsches Sheet oder verändert", "No es esa hoja, o está reducida o editada", "Non è quel foglio, o è stato modificato" } },
        { "mal_imagen", new[] { "This file can't be read as an image", "画像として読み込めません", "Ce fichier n'est pas une image lisible", "Diese Datei ist kein lesbares Bild", "Este archivo no se puede leer como imagen", "Questo file non è un'immagine leggibile" } },
        { "abrir_hoja", new[] { "OPEN ITS PAGE", "ページを開く", "OUVRIR SA PAGE", "SEITE ÖFFNEN", "ABRIR SU PÁGINA", "APRI LA PAGINA" } },
        { "agregar_hoja", new[] { "ADD SHEET", "シートを追加", "AJOUTER LA PLANCHE", "SHEET HINZUFÜGEN", "AGREGAR HOJA", "AGGIUNGI FOGLIO" } },
        { "guardar", new[] { "SAVE", "保存", "ENREGISTRER", "SPEICHERN", "GUARDAR", "SALVA" } },
        { "guardado", new[] { "Saved.", "保存しました。", "Enregistré.", "Gespeichert.", "Guardado.", "Salvato." } },
        { "atras", new[] { "BACK", "戻る", "RETOUR", "ZURÜCK", "ATRÁS", "INDIETRO" } },
        { "sigue", new[] { "NEXT", "次へ", "SUIVANT", "WEITER", "SIGUIENTE", "AVANTI" } },
        { "instalar", new[] { "INSTALL", "インストール", "INSTALLER", "INSTALLIEREN", "INSTALAR", "INSTALLA" } },
        { "cancelar", new[] { "CANCEL", "キャンセル", "ANNULER", "ABBRECHEN", "CANCELAR", "ANNULLA" } },
        { "paso_rom", new[] { "Reading the ROM", "ROM を読み込み中", "Lecture de la ROM", "ROM wird gelesen", "Leer la ROM", "Lettura della ROM" } },
        { "paso_traducir", new[] { "Translating the game's code", "ゲームのコードを変換中", "Traduction du code du jeu", "Spielcode wird übersetzt", "Traducir el código del juego", "Traduzione del codice" } },
        { "paso_compilar", new[] { "Compiling for this computer", "この PC 用にコンパイル中", "Compilation pour cet ordinateur", "Kompilieren für diesen Computer", "Compilar para este PC", "Compilazione per questo PC" } },
        { "paso_enlazar", new[] { "Putting the program together", "プログラムを組み立て中", "Assemblage du programme", "Programm wird zusammengesetzt", "Armar el programa", "Assemblaggio del programma" } },
        { "paso_colocar", new[] { "Copying to the folder", "フォルダーにコピー中", "Copie dans le dossier", "Kopieren in den Ordner", "Copiar a la carpeta", "Copia nella cartella" } },
        { "espera", new[] { "The computer may be slower for a few minutes.", "数分間、PC の動作が遅くなることがあります。", "L'ordinateur peut être plus lent quelques minutes.", "Der Computer kann einige Minuten langsamer sein.", "El PC puede ir más lento durante unos minutos.", "Il computer può rallentare per qualche minuto." } },
        { "hecho", new[] {
            "All done!\n\nOpen SonicBattle.exe in the folder to play. Your saves are in \"saves\".\n\nThe installed game contains code from your ROM: it is for your own use, don't share it.",
            "完了しました！\n\nフォルダー内の SonicBattle.exe を開いて遊べます。セーブデータは「saves」にあります。\n\nインストールされたゲームには ROM のコードが含まれています。個人で使用し、共有しないでください。",
            "C'est prêt !\n\nOuvrez SonicBattle.exe dans le dossier pour jouer. Vos sauvegardes sont dans « saves ».\n\nLe jeu installé contient du code de votre ROM : il est pour votre usage, ne le partagez pas.",
            "Fertig!\n\nÖffne SonicBattle.exe im Ordner, um zu spielen. Deine Spielstände liegen in „saves“.\n\nDas installierte Spiel enthält Code deines ROMs: nur für dich, bitte nicht weitergeben.",
            "¡Listo!\n\nAbre SonicBattle.exe en la carpeta para jugar. Tus partidas están en \"saves\".\n\nEl juego instalado contiene código de tu ROM: es para tu uso, no lo compartas.",
            "Fatto!\n\nApri SonicBattle.exe nella cartella per giocare. I salvataggi sono in \"saves\".\n\nIl gioco installato contiene codice della tua ROM: è per uso personale, non condividerlo." } },
        { "acceso", new[] { "DESKTOP SHORTCUT", "デスクトップに作成", "RACCOURCI BUREAU", "DESKTOP-SYMBOL", "ACCESO DIRECTO", "COLLEGAMENTO" } },
        { "acceso_hecho", new[] { "Shortcut created", "ショートカットを作成しました", "Raccourci créé", "Verknüpfung erstellt", "Acceso directo creado", "Collegamento creato" } },
        { "salir", new[] { "EXIT", "終了", "QUITTER", "BEENDEN", "SALIR", "ESCI" } },
        { "jugar", new[] { "PLAY", "プレイ", "JOUER", "SPIELEN", "JUGAR", "GIOCA" } },
        { "reintentar", new[] { "TRY AGAIN", "再試行", "RÉESSAYER", "NOCHMAL", "REINTENTAR", "RIPROVA" } },
        { "ver", new[] { "SEE THE LOG", "ログを見る", "VOIR LE JOURNAL", "PROTOKOLL ANSEHEN", "VER EL REGISTRO", "VEDI IL REGISTRO" } },
        { "fallo", new[] { "The installation couldn't be finished.", "インストールを完了できませんでした。", "L'installation n'a pas pu aboutir.", "Die Installation konnte nicht abgeschlossen werden.", "No se pudo terminar la instalación.", "Impossibile completare l'installazione." } },
        { "cancelado", new[] { "Installation cancelled.", "インストールを中止しました。", "Installation annulée.", "Installation abgebrochen.", "Instalación cancelada.", "Installazione annullata." } },
        { "juego_abierto", new[] { "The game is open. Close it and try again.", "ゲームが起動中です。終了してから再試行してください。", "Le jeu est ouvert. Fermez-le et réessayez.", "Das Spiel ist geöffnet. Schließe es und versuche es erneut.", "El juego está abierto. Ciérralo y vuelve a intentarlo.", "Il gioco è aperto. Chiudilo e riprova." } },
        { "sin_kit", new[] { "The \"kit\" folder is missing or incomplete. Extract the whole ZIP and open the installer from there.", "「kit」フォルダーがないか不完全です。ZIP をすべて展開してから開いてください。", "Le dossier « kit » est absent ou incomplet. Extrayez tout le ZIP et ouvrez l'installation depuis là.", "Der Ordner „kit“ fehlt oder ist unvollständig. Entpacke das ganze ZIP und starte von dort.", "Falta la carpeta \"kit\" o está incompleta. Extrae todo el ZIP y abre el instalador desde ahí.", "La cartella \"kit\" manca o è incompleta. Estrai tutto lo ZIP e apri da lì." } },
        { "mal_pc", new[] { "A 64-bit Windows 10 or 11 is needed.", "64 ビット版の Windows 10 または 11 が必要です。", "Windows 10 ou 11 64 bits est nécessaire.", "Windows 10 oder 11 (64 Bit) wird benötigt.", "Hace falta Windows 10 u 11 de 64 bits.", "Serve Windows 10 o 11 a 64 bit." } },
        { "juego_fallo", new[] { "The game closed with an error. Its log is in:", "ゲームがエラーで終了しました。ログ:", "Le jeu s'est fermé sur une erreur. Journal :", "Das Spiel wurde mit einem Fehler beendet. Protokoll:", "El juego se cerró con un error. Su registro está en:", "Il gioco si è chiuso con un errore. Registro:" } },
    };
    public static string Decir(string clave)
    {
        string[] t;
        int i = System.Array.IndexOf(Codigos, Actual);
        return todas.TryGetValue(clave, out t) ? t[i < 0 ? 0 : i] : clave;
    }
}
