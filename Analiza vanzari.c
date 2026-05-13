#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX 5000
#define S   100
typedef struct { char key[S]; double rev; int cnt; } Entry;
void trim(char* s) {
    int n = strlen(s);
    while (n > 0 && (s[n-1]=='\n'||s[n-1]=='\r'||s[n-1]==' ')) s[--n]=0;
}
int find(Entry* A, int* n, const char* key) {
    for (int i = 0; i < *n; i++)
        if (strcmp(A[i].key, key)==0) return i;
    if (*n < MAX) { strncpy(A[*n].key, key, S-1); return (*n)++; }
    return 0;
}
int cmp(const void* a, const void* b) {
    return (((Entry*)b)->rev > ((Entry*)a)->rev) ? 1 : -1;
}
void bar(double val, double maxVal) {
    int w = (maxVal > 0) ? (int)(val/maxVal*35) : 0;
    for (int i=0; i<w; i++) printf("#");
}
int main() {
    char fname[200];
    printf("Fisier CSV (Enter = sales.csv): ");
    fgets(fname, sizeof(fname), stdin);
    trim(fname);
    if (!strlen(fname)) strcpy(fname, "sales.csv");
    FILE* fp = fopen(fname, "r");
    if (!fp) { printf("Eroare: nu pot deschide '%s'\n", fname); return 1; }
    double  monthly_rev[13]  = {0};
    int     monthly_cnt[13]  = {0};
    Entry   products[MAX];   int np = 0;
    Entry   categories[MAX]; int nc = 0;
    Entry   subcats[MAX];    int ns = 0;
    double  sc_monthly[MAX][13];
    memset(sc_monthly, 0, sizeof(sc_monthly));
    Entry   country_city[MAX*3]; int ncc = 0;  /* key = "tara|oras" */
    Entry   countries[MAX];      int nctr = 0;
    char line[512];
    fgets(line, sizeof(line), fp);
    int total = 0;
    while (fgets(line, sizeof(line), fp)) {
        char date[20], pid[20], pname[S], cat[S], subcat[S];
        char price_s[20], qty_s[20], country[S], city[S];
        char* p = line;
        #define NEXT(dst, size) { int i=0; \
            if(*p=='"'){p++; while(*p&&!(*p=='"')){if(i<size-1)dst[i++]=*p; p++;} if(*p)p++;} \
            else { while(*p&&*p!=','&&*p!='\n'){if(i<size-1)dst[i++]=*p; p++;} } \
            dst[i]=0; if(*p==',')p++; }
        NEXT(date,20) NEXT(pid,20) NEXT(pname,S) NEXT(cat,S) NEXT(subcat,S)
        NEXT(price_s,20) NEXT(qty_s,20) NEXT(country,S) NEXT(city,S)
        int yr, mo, dy;
        if (sscanf(date, "%d-%d-%d", &yr, &mo, &dy) != 3) continue;
        if (mo < 1 || mo > 12) continue;
        double rev = atof(price_s) * atoi(qty_s);
        total++;
        monthly_rev[mo] += rev;
        monthly_cnt[mo]++;
        int ip = find(products, &np, pname);
        products[ip].rev += rev;
        products[ip].cnt++;
        int ic = find(categories, &nc, cat);
        categories[ic].rev += rev;
        categories[ic].cnt++;
        char combo[S*2]; snprintf(combo, sizeof(combo), "%s|%s", country, city);
        int icc = find(country_city, &ncc, combo);
        country_city[icc].rev += rev;
        int ictr = find(countries, &nctr, country);
        countries[ictr].rev += 0; /* doar inregistram tara */
        int is = find(subcats, &ns, subcat);
        subcats[is].rev += rev;
        sc_monthly[is][mo] += rev;
    }
    fclose(fp);
    printf("\n>> %d tranzactii incarcate.\n", total);
    const char* luni[] = {"","Ian","Feb","Mar","Apr","Mai","Iun",
                              "Iul","Aug","Sep","Oct","Nov","Dec"};
    int opt;
    while (1) {
        puts("\n==========================================");
        puts(" 1. Venit total pe luna");
        puts(" 2. Top 5 produse dupa venit");
        puts(" 3. Distributia pe categorii");
        puts(" 4. Orasele cu vanzari maxime / tara");
        puts(" 5. Tendinte lunare pe subcategorii");
        puts(" 0. Iesire");
        puts("==========================================");
        printf("Optiunea: "); scanf("%d", &opt);
        if (opt == 1) {
            double maxR = 0;
            for (int m=1; m<=12; m++) if (monthly_rev[m]>maxR) maxR=monthly_rev[m];
            puts("\n--- Q1: Venit total pe luna ---");
            printf("%-5s | %-25s | %s\n","Luna","Venit ($)","Tranzactii");
            puts("------+---------------------------+-----------");
            for (int m=1; m<=12; m++) {
                printf("%-5s | %25.2f | %d\n", luni[m], monthly_rev[m], monthly_cnt[m]);
            }
            puts("\nGrafic:");
            for (int m=1; m<=12; m++) {
                printf("%-3s |", luni[m]);
                bar(monthly_rev[m], maxR);
                printf(" %.0f\n", monthly_rev[m]);
            }
        }
        else if (opt == 2) {
            qsort(products, np, sizeof(Entry), cmp);
            puts("\n--- Q2: Top 5 produse dupa venit ---");
            printf("%-3s | %-22s | %-18s | %s\n","Loc","Produs","Venit ($)","Cant.");
            puts("----+------------------------+--------------------+------");
            for (int i=0; i<5 && i<np; i++)
                printf("%-3d | %-22s | %18.2f | %d\n",
                       i+1, products[i].key, products[i].rev, products[i].cnt);
        }
        else if (opt == 3) {
            qsort(categories, nc, sizeof(Entry), cmp);
            double total_rev = 0;
            for (int i=0; i<nc; i++) total_rev += categories[i].rev;
            puts("\n--- Q3: Distributia pe categorii ---");
            printf("%-22s | %-18s | %-7s | %s\n","Categorie","Venit ($)","%","Tranz.");
            puts("-----------------------+--------------------+---------+-------");
            for (int i=0; i<nc; i++)
                printf("%-22s | %18.2f | %6.2f%% | %d\n",
                       categories[i].key, categories[i].rev,
                       categories[i].rev/total_rev*100, categories[i].cnt);
            puts("\nGrafic (top 10):");
            for (int i=0; i<10 && i<nc; i++) {
                printf("%-15s |", categories[i].key);
                bar(categories[i].rev, categories[0].rev);
                printf(" %.0f\n", categories[i].rev);
            }
        }
        else if (opt == 4) {
            puts("\n--- Q4: Orasul cu vanzari maxime pentru fiecare tara ---");
            printf("%-30s | %-25s | %s\n","Tara","Oras","Venit ($)");
            puts("-------------------------------+---------------------------+----------");
            for (int t=0; t<nctr; t++) {
                double best = -1; char bestCity[S] = "";
                for (int i=0; i<ncc; i++) {
                    char tmp[S*2]; strncpy(tmp, country_city[i].key, sizeof(tmp)-1);
                    char* sep = strchr(tmp, '|');
                    if (!sep) continue;
                    *sep = 0;
                    if (strcmp(tmp, countries[t].key)==0 && country_city[i].rev > best) {
                        best = country_city[i].rev;
                        strncpy(bestCity, sep+1, S-1);
                    }
                }
                printf("%-30s | %-25s | %.2f\n", countries[t].key, bestCity, best);
            }
        }
        else if (opt == 5) {
            qsort(subcats, ns, sizeof(Entry), cmp);
            int show = ns < 10 ? ns : 10;
            puts("\n--- Q5: Tendinte lunare (Top 10 subcategorii) ---");
            printf("%-18s |", "Subcategorie");
            for (int m=1; m<=12; m++) printf(" %-7s|", luni[m]);
            printf(" Tendinta\n");
            puts("-------------------+--------+--------+--------+--------+--------+--------+--------+--------+--------+--------+--------+--------+----------");
            for (int i=0; i<show; i++) {
                printf("%-18s |", subcats[i].key);
                for (int m=1; m<=12; m++) printf(" %7.0f|", sc_monthly[i][m]);
                double h1=0, h2=0;
                for (int m=1; m<=6;  m++) h1 += sc_monthly[i][m];
                for (int m=7; m<=12; m++) h2 += sc_monthly[i][m];
                printf(" %s\n", h2>h1*1.05 ? "CRESTE ▲" : h2<h1*0.95 ? "SCADE  ▼" : "STABIL ─");
            }
        }
        else if (opt == 0) { puts("La revedere!"); break; }
        else puts("Optiune invalida.");
    }
    return 0;
}
