#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <commctrl.h>
#include <commdlg.h>

#define ID_TAB 102
#define MAX_SEKME 10

typedef struct {
    char ad[64];
    char yol[260];
    char *icerik;
} Sekme;

Sekme sekmeler[MAX_SEKME];
int sekmeSayisi = 0;
int aktifSekme = 0;
HWND hTab;


#define ID_EDIT 	 101
#define ID_YENI      201
#define ID_AC        202
#define ID_KAYDET    203
#define ID_CHROME    301
#define ID_EDGE      302
#define ID_FIREFOX   303
#define ID_C_DERLE   401

char aktifDosya[260] = "index.html";
HWND hEdit;
// Ekstra linker ayarı gerektirmeyen Dosya Seçme Penceresi
int DosyaSecPenceresi(HWND hwnd, char* yol, int kaydetModu) {
    OPENFILENAMEA ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = yol;
    ofn.nMaxFile = 260;
    ofn.lpstrFilter = "Tum Dosyalar (*.*)\0*.*\0HTML Dosyalari (*.html)\0*.html\0C Dosyalari (*.c)\0*.c\0";
    ofn.Flags = kaydetModu ? OFN_OVERWRITEPROMPT : (OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST);

    return kaydetModu ? GetSaveFileNameA(&ofn) : GetOpenFileNameA(&ofn);
}


void DosyadanYukle(HWND hwnd, const char* yol) {
    FILE* f = fopen(yol, "rb");
    if (f) {
        fseek(f, 0, SEEK_END);
        long boyut = ftell(f);
        fseek(f, 0, SEEK_SET);
        char* buf = (char*)malloc(boyut + 1);
        if (buf) {
            fread(buf, 1, boyut, f);
            buf[boyut] = '\0';
            SetWindowTextA(hwnd, buf);
            free(buf);
        }
        fclose(f);
    }
}

void SekmeMetniniKaydet(int index) {
    if (index < 0 || index >= sekmeSayisi) return;
    int len = GetWindowTextLengthA(hEdit);
    if (sekmeler[index].icerik) free(sekmeler[index].icerik);
    sekmeler[index].icerik = (char*)malloc(len + 1);
    if (sekmeler[index].icerik) {
        GetWindowTextA(hEdit, sekmeler[index].icerik, len + 1);
    }
}

void SekmeyeGec(HWND hwnd, int yeniIndex) {
    if (yeniIndex < 0 || yeniIndex >= sekmeSayisi) return;
    SekmeMetniniKaydet(aktifSekme);
    aktifSekme = yeniIndex;
    SendMessageA(hTab, TCM_SETCURSEL, aktifSekme, 0);
    SetWindowTextA(hEdit, sekmeler[aktifSekme].icerik ? sekmeler[aktifSekme].icerik : "");
    strcpy(aktifDosya, sekmeler[aktifSekme].yol);
    SetWindowTextA(hwnd, sekmeler[aktifSekme].ad);
}

void YeniSekmeEkle(HWND hwnd, const char* ad, const char* yol, const char* baslangicMetni) {
    if (sekmeSayisi >= MAX_SEKME) {
        MessageBoxA(hwnd, "En fazla 10 sekme acabilirsiniz!", "BirdHtml", MB_OK);
        return;
    }
    if (sekmeSayisi > 0) SekmeMetniniKaydet(aktifSekme);

    int idx = sekmeSayisi++;
    strcpy(sekmeler[idx].ad, ad);
    strcpy(sekmeler[idx].yol, yol);
    sekmeler[idx].icerik = strdup(baslangicMetni);

    TCITEMA tie = {0};
    tie.mask = TCIF_TEXT;
    tie.pszText = sekmeler[idx].ad;
    SendMessageA(hTab, TCM_INSERTITEMA, idx, (LPARAM)&tie);

    aktifSekme = idx;
    SendMessageA(hTab, TCM_SETCURSEL, aktifSekme, 0);
    SetWindowTextA(hEdit, sekmeler[aktifSekme].icerik);
    strcpy(aktifDosya, sekmeler[aktifSekme].yol);
}

WNDPROC wpOrigEditProc;

void AkilliEnter(HWND hwnd) {
    DWORD start, end;
    SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);

    int lineIdx = SendMessage(hwnd, EM_LINEFROMCHAR, start, 0);
    int lineStart = SendMessage(hwnd, EM_LINEINDEX, lineIdx, 0);

    char lineBuf[1024] = {0};
    *(WORD*)lineBuf = sizeof(lineBuf) - 1;
    int copied = SendMessage(hwnd, EM_GETLINE, lineIdx, (LPARAM)lineBuf);
    lineBuf[copied] = '\0';

    char indent[256] = {0};
    int i = 0, j = 0;
    while (lineBuf[i] == ' ' || lineBuf[i] == '\t') {
        if (lineBuf[i] == '\t') {
            strcat(indent, "    ");
            j += 4;
        } else {
            indent[j++] = ' ';
            indent[j] = '\0';
        }
        i++;
    }

    char prevChar = (start > lineStart && (start - lineStart - 1) < copied) ? lineBuf[start - lineStart - 1] : 0;
	char *uzanti = strrchr(aktifDosya, '.');
	int htmlMi = (uzanti != NULL && _stricmp(uzanti, ".html") == 0);
	
	if (prevChar == '{' || (prevChar == '>' && htmlMi)) {
    	strcat(indent, "    ");
	}


    char insertText[300];
    sprintf(insertText, "\r\n%s", indent);
    SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)insertText);
}

void DosyayaKaydet(HWND hwnd, const char* dosyaAdi) {
    int len = GetWindowTextLength(hwnd);
    char* buf = (char*)malloc(len + 1);
    if (buf) {
        GetWindowText(hwnd, buf, len + 1);
        FILE* f = fopen(dosyaAdi, "wb");
        if (f) {
            fwrite(buf, 1, len, f);
            fclose(f);
        }
        free(buf);
    }
}

int KapanmayanEtiketMi(const char* etiket) {
    const char* liste[] = {
        "area", "base", "br", "col", "embed", "hr", "img", 
        "input", "link", "meta", "param", "source", "track", "wbr"
    };
    int toplam = sizeof(liste) / sizeof(liste[0]);

    for (int i = 0; i < toplam; i++) {
        // Büyük/küçük harf duyarsız karşılaştırma (<BR> veya <br> ikisini de yakalar)
        if (_stricmp(etiket, liste[i]) == 0) {
            return 1; // Evet, bu etiket kapanmaz
        }
    }
    return 0; // Hayır, normal etiket (<div>, <p> vb.)
}


LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CHAR) {
        char ch = (char)wParam;
        const char* pair = NULL;

        if (ch == '"') pair = "\"\"";
        else if (ch == '(') pair = "()";
        else if (ch == '{') pair = "{}";
        else if (ch == '[') pair = "[]";

        if (pair != NULL) {
            SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)pair);
            DWORD start, end;
            SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            SendMessage(hwnd, EM_SETSEL, start - 1, start - 1);
            return 0;
        }

        if (ch == '\t') {
            SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)"    ");
            return 0;
        }
        // "..." yazılınca VS Code HTML5 iskeletini otomatik getirir
		char *uzantiNokta = strrchr(aktifDosya, '.');
		if (ch == '.' && uzantiNokta != NULL && _stricmp(uzantiNokta, ".html") == 0) {
    		DWORD start, end;
    		SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
    		if (start == end && start >= 2) {
        	int len = GetWindowTextLength(hwnd);
        	char *buf = (char*)malloc(len + 1);
        	if (buf) {
            	GetWindowText(hwnd, buf, len + 1);
            // İmlecin hemen solundaki 2 karakter de nokta ise (üçüncü noktaya basıldıysa)
            	if (buf[start - 1] == '.' && buf[start - 2] == '.') {
 					SendMessage(hwnd, EM_SETSEL, start - 2, start);
                	const char *iskelet =
                    	"<!DOCTYPE html>\r\n"
                    	"<html lang=\"en\">\r\n"
                    	"<head>\r\n"
                    	"    <meta charset=\"UTF-8\">\r\n"
                    	"    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\r\n"
                    	"    <title>Document</title>\r\n"
                    	"    <style>\r\n"
                    	"        \r\n"
                    	"    </style>\r\n"
                    	"</head>\r\n"
                    	"<body>\r\n"
                    	"    \r\n"
                    	"    <script>\r\n"
                    	"        \r\n"
                    	"    </script>\r\n"
                    	"</body>\r\n"
                    	"</html>";
                	SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)iskelet);
                	free(buf);
                	return 0;
            	}
            free(buf);
        }
    }
}


        if (ch == '\r') {
            AkilliEnter(hwnd);
            return 0;
        }

        // Otomatik HTML Etiket Kapatma (<head> -> </head>)
        char *uzanti = strrchr(aktifDosya, '.');
		if (ch == '>' && uzanti != NULL && _stricmp(uzanti, ".html") == 0) {
            DWORD start, end;
            SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            int len = GetWindowTextLength(hwnd);
            char *buf = (char*)malloc(len + 1);

            if (buf) {
                GetWindowText(hwnd, buf, len + 1);
                int i = (int)start - 1;
                while (i >= 0 && buf[i] != '<' && buf[i] != '>' && buf[i] != '\n') {
                    i--;
                }

                if (i >= 0 && buf[i] == '<' && buf[i + 1] != '/' && buf[i + 1] != '!' && buf[start - 1] != '/') {
                    char etiket[64] = {0};
                    int j = 0;
                    int k = i + 1;
                    while (k < (int)start && buf[k] != ' ' && j < 60) {
                        etiket[j++] = buf[k++];
                    }
                    etiket[j] = '\0';

                    if (j > 0) {
                        char kapanis[80];
                        sprintf(kapanis, "></%s>", etiket);
                        SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)kapanis);

                        DWORD yeniPos;
                        SendMessage(hwnd, EM_GETSEL, (WPARAM)&yeniPos, (LPARAM)&end);
                        int geriAdim = j + 3;
                        SendMessage(hwnd, EM_SETSEL, yeniPos - geriAdim, yeniPos - geriAdim);
                        free(buf);
                        return 0;
                    }
                }
                free(buf);
            }
		}
    }
    else if (msg == WM_KEYDOWN) {
        // İkili Silme ("" veya () ortasındayken Backspace basınca ikisini birden siler)
        if (wParam == VK_BACK) {
            DWORD start, end;
            SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);

            if (start == end && start > 0) {
                int len = GetWindowTextLength(hwnd);
                char *buf = (char*)malloc(len + 1);
                if (buf) {
                    GetWindowText(hwnd, buf, len + 1);
                    char sol = buf[start - 1];
                    char sag = buf[start];

                    if ((sol == '"' && sag == '"') ||
                        (sol == '(' && sag == ')') ||
                        (sol == '{' && sag == '}') ||
                        (sol == '[' && sag == ']')) {
                        SendMessage(hwnd, EM_SETSEL, start - 1, start + 1);
                        SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)"");
                        free(buf);
                        return 0;
                    }
                    free(buf);
                }
            }
        }

        // F5: Kaydet ve Tarayıcıda Canlı Aç!
        if (wParam == VK_F5) {
            DosyayaKaydet(hwnd, "index.html");
            system("start index.html");
            return 0;
        }

        // Ctrl + S: Kaydet
        if (wParam == 'S' && (GetKeyState(VK_CONTROL) & 0x8000)) {
        	char dosyaYolu[MAX_PATH] = "";
        	OPENFILENAMEA ofn = {0};
        	ofn.lStructSize = sizeof(ofn);
        	ofn.hwndOwner = hwnd;
        	ofn.lpstrFile = dosyaYolu;
        	ofn.nMaxFile = MAX_PATH;
        	ofn.lpstrFilter = "Tum Dosyalar (*.*)\0*.*\0HTML Dosyalari (*.html)\0*.html\0C Dosyalari (*.c)\0*.c\0";
        	ofn.Flags = OFN_OVERWRITEPROMPT;
        	if (GetSaveFileNameA(&ofn)) {
				DosyayaKaydet(hwnd, dosyaYolu);
				strcpy(aktifDosya, dosyaYolu);
				strcpy(sekmeler[aktifSekme].yol, dosyaYolu);
				char *ad = strrchr(dosyaYolu, '\\');
			if (ad) ad++; else ad = dosyaYolu;
			strcpy(sekmeler[aktifSekme].ad, ad);
			TCITEMA tie = {0};
			tie.mask = TCIF_TEXT;
			tie.pszText = sekmeler[aktifSekme].ad;
			SendMessageA(hTab, TCM_SETITEMA, aktifSekme, (LPARAM)&tie);

			}
            return 0;
        }
    }
    return CallWindowProc(wpOrigEditProc, hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HMENU hMenu = CreateMenu();
            HMENU hDosya = CreatePopupMenu();
            AppendMenuA(hDosya, MF_STRING, ID_YENI, "Yeni Sekme / Dosya");
            AppendMenuA(hDosya, MF_STRING, ID_AC, "Dosya Ac...");
            AppendMenuA(hDosya, MF_STRING, ID_KAYDET, "Farkli Kaydet...");

            HMENU hTarayici = CreatePopupMenu();
            AppendMenuA(hTarayici, MF_STRING, ID_CHROME, "Google Chrome'da Ac");
            AppendMenuA(hTarayici, MF_STRING, ID_EDGE, "Microsoft Edge'de Ac");
            AppendMenuA(hTarayici, MF_STRING, ID_FIREFOX, "Firefox'ta Ac");

            AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hDosya, "Dosya");
            AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hTarayici, "Tarayicida Ac");
            HMENU hC = CreatePopupMenu();
            AppendMenuA(hMenu, MF_STRING, ID_C_DERLE, "GCC Derle");
            SetMenu(hwnd, hMenu);

            // 1. Üst Sekme Çubuğu (0 ile 28 piksel arası)
            InitCommonControls();
            hTab = CreateWindowExA(0, WC_TABCONTROLA, "", WS_CHILD | WS_VISIBLE | TCS_TABS,
                0, 0, 800, 28, hwnd, (HMENU)ID_TAB, GetModuleHandle(NULL), NULL);

            // 2. Yazı Kutusu (28. pikselden aşağısı - sekmelerin altında durur!)
            hEdit = CreateWindowEx(
                0, "EDIT", "",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN,
                0, 28, 800, 572,
                hwnd, (HMENU)ID_EDIT, GetModuleHandle(NULL), NULL
            );
            wpOrigEditProc = (WNDPROC)SetWindowLongPtr(hEdit, GWLP_WNDPROC, (LONG_PTR)EditSubclassProc);

            HFONT hFont = CreateFontA(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");
            SendMessage(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessage(hTab, WM_SETFONT, (WPARAM)hFont, TRUE);

            // Açılışta ilk sekmeyi oluştur
            YeniSekmeEkle(hwnd, "main", "main", "");
            SetFocus(hEdit);
            break;
        }
        case WM_NOTIFY: {
            // Üstteki sekmelerden birine tıklandığında içeriği değiştirir
            LPNMHDR nm = (LPNMHDR)lParam;
            if (nm->idFrom == ID_TAB && nm->code == TCN_SELCHANGE) {
                int secilen = SendMessageA(hTab, TCM_GETCURSEL, 0, 0);
                SekmeyeGec(hwnd, secilen);
            }
            break;
        }
        case WM_COMMAND: {
            char komut[512];
            switch (LOWORD(wParam)) {
                case ID_YENI: {
                    char yeniAd[32];
                    sprintf(yeniAd, "main%d", sekmeSayisi + 1);
                    YeniSekmeEkle(hwnd, yeniAd, yeniAd, "");
                    break;
                }
                case ID_AC:
                    if (DosyaSecPenceresi(hwnd, aktifDosya, 0)) {
                        YeniSekmeEkle(hwnd, aktifDosya, aktifDosya, "");
                        DosyadanYukle(hEdit, aktifDosya);
                        SekmeMetniniKaydet(aktifSekme);
                    }
                    break;
                case ID_KAYDET:
                    if (DosyaSecPenceresi(hwnd, aktifDosya, 1)) {
                        DosyayaKaydet(hEdit, aktifDosya);
                        strcpy(sekmeler[aktifSekme].yol, aktifDosya);
                        SetWindowTextA(hwnd, aktifDosya);
                    }
                    break;
                case ID_CHROME:
                    DosyayaKaydet(hEdit, aktifDosya);
                    sprintf(komut, "start chrome \"%s\"", aktifDosya);
                    system(komut);
                    break;
                case ID_EDGE:
                    DosyayaKaydet(hEdit, aktifDosya);
                    sprintf(komut, "start msedge \"%s\"", aktifDosya);
                    system(komut);
                    break;
                case ID_FIREFOX:
                    DosyayaKaydet(hEdit, aktifDosya);
                    sprintf(komut, "start firefox \"%s\"", aktifDosya);
                    system(komut);
                    break;
                case ID_C_DERLE:
                    DosyayaKaydet(hEdit, aktifDosya);
                    sprintf(komut, "start cmd /k gcc \"%s\" -o program.exe && program.exe", aktifDosya);
                    system(komut);
                    break;
            }
            break;
        }
        case WM_SIZE:
            MoveWindow(hTab, 0, 0, LOWORD(lParam), 28, TRUE);
            MoveWindow(hEdit, 0, 28, LOWORD(lParam), HIWORD(lParam) - 28, TRUE);
            break;
        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, RGB(230, 230, 230));
            SetBkColor(hdc, RGB(30, 30, 30));
            return (LRESULT)CreateSolidBrush(RGB(30, 30, 30));
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}
int main() {
    HINSTANCE hInstance = GetModuleHandle(NULL);
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "BirdHtmlClass";
    wc.hCursor = LoadCursor(NULL, IDC_IBEAM);

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0, "BirdHtmlClass", "BirdHtml v0.3 - [F5: Tarayicida Ac | Ctrl+S: Kaydet]",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 650,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
