// @range 0x088044B8-0x08804508
// @data 0x08808830-0x08808840
extern char *strcpy(char *, const char *); extern char *strcat(char *, const char *); extern void *memset(void *, int, unsigned int);

extern void YgSys_Ms_GetDirName(char *out);


/* 0x088044b8: builds "/PSP/SAVEDATA/<GAMEID>" */
void save_path_build(char *out)
{
    char id[32];

    strcpy(out, "/PSP/SAVEDATA/");
    memset(id, 0, sizeof id);
    YgSys_Ms_GetDirName(id);
    strcat(out, id);
}
