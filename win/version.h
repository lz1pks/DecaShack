// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// The one place for the version number: window title, file properties, network identification
#define DECA_VERSION "2.12"
#define DECA_VERSION_SHORT "2.12"
#ifdef DECA_XP // Windows XP: fonts that exist there, and the decoding time in the status line, because its PCs are slow
#define DECA_EDITION " XP"
#define DECA_FONT L"Tahoma"
#define DECA_FIXED L"Lucida Console"
#define DECA_SHOW_TIME 1
#else
#define DECA_EDITION ""
#define DECA_FONT L"Segoe UI"
#define DECA_FIXED L"Consolas"
#define DECA_SHOW_TIME 0
#endif
#define DECA_VERSION_NUM 2,12,0,0
