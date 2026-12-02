/* EU: when YgSys_GetSaleZone() is 6 the card detail window gets the OCG pack names and lists of all five
   languages (zones 2..6: g, f, i, s, b), loaded from the per-zone files of a module's resource table. */
#ifndef OCG_EU_H
#define OCG_EU_H

typedef struct {
    void *names[7];
    void *lists[7];
} OcgPackSet;

int YgSys_GetSaleZone(void);
void ehsys_0885A298(void *list_gim, OcgPackSet *set); /* SetViewOCGPackList for all zones */

/* `base` is the id of the zone 0 names file; each zone has its names file, then its list file */
#define OCG_SET_ALL_ZONES(get, gim, base)                  \
    {                                                      \
        OcgPackSet set;                                    \
        int zone;                                          \
        for (zone = 2; zone <= 6; zone++) {                 \
            set.names[zone] = get((base) + zone * 2);      \
            set.lists[zone] = get((base) + 1 + zone * 2);  \
        }                                                  \
        ehsys_0885A298(gim, &set);                         \
    }

#endif
