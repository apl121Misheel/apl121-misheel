/*
 * APL121 — Бие даалт №2: Агаарын чанарын мэдээллийн сан
 * Бие даалт №1 (7 хоногийн PM2.5 тайлан)-ийг өргөжүүлсэн.
 * Оюутан: Э.Мишээл
 *
 * Компайл:  gcc -Wall -Wextra -o aqi main.c
 * Ажиллуулах: bd2/ хавтас дотроос ./aqi  (Windows: aqi.exe)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_RECORDS    200
#define NAME_LEN       40
#define DATE_LEN       11                 /* "YYYY-MM-DD" + '\0' */
#define DATA_FILE      "data/measurements.txt"
#define DISTRICT_COUNT 9

/* Ш1: нэг хэмжилтийн бичлэг */
typedef struct {
    int   id;                  /* давтагдахгүй дугаар          */
    char  district[NAME_LEN];  /* дүүргийн нэр                 */
    char  date[DATE_LEN];      /* огноо: YYYY-MM-DD            */
    float pm;                  /* PM2.5, мкг/м3 (0-500)        */
} Measurement;

const char *DISTRICTS[DISTRICT_COUNT] = {
    "Баянзүрх", "Баянгол", "Сүхбаатар", "Чингэлтэй", "Хан-Уул",
    "Сонгинохайрхан", "Налайх", "Багануур", "Багахангай"
};

/* ---------- Функцийн прототипүүд (Ш2) ---------- */
/* Оролт ба шалгалт */
int   readInt(const char *prompt, int min, int max);
float readFloat(const char *prompt, float min, float max);
void  readText(const char *prompt, char *buffer, int size);
void  readDate(const char *prompt, char *date);
int   isValidDate(const char *date);
int   isValidMonth(const char *month);
int   chooseDistrict(void);
/* Хэвлэх */
void  showMenu(void);
const char *getAQIClass(float pm);
void  printPadded(const char *text, int width);
void  printHeader(void);
void  printRow(const Measurement *m);
/* Файл */
int   loadFromFile(Measurement arr[], int *count);
int   saveToFile(const Measurement arr[], int count);
int   getNextId(const Measurement arr[], int count);
/* Үндсэн үйлдлүүд */
void  addMeasurement(Measurement arr[], int *count, int *nextId);
void  listAll(const Measurement arr[], int count);
int   findById(const Measurement arr[], int n, int id);
void  searchById(const Measurement arr[], int count);
void  filterByDistrict(const Measurement arr[], int count);
void  swapRecords(Measurement *a, Measurement *b);
void  sortByPm(Measurement arr[], int n);
void  sortByDate(Measurement arr[], int n);
void  showSorted(const Measurement arr[], int count, int byPm);
void  monthlyReport(const Measurement arr[], int count);
void  editMeasurement(Measurement *m);
void  editById(Measurement arr[], int count);
void  deleteMeasurement(Measurement arr[], int *count);

/* ================================ main ================================ */
int main(void) {
    Measurement records[MAX_RECORDS];
    int count = 0, nextId, choice;

#ifdef _WIN32
    system("chcp 65001 > nul");           /* Windows консолд кирилл харуулах */
#endif
    if (loadFromFile(records, &count))
        printf("Файлаас %d хэмжилт ачааллаа.\n", count);
    else
        printf("Өгөгдлийн файл олдсонгүй. Хоосон сангаас эхэллээ.\n");
    nextId = getNextId(records, count);

    do {                                  /* Ш3: давталттай цэс */
        showMenu();
        choice = readInt("Сонголт: ", 0, 9);
        switch (choice) {
            case 1: addMeasurement(records, &count, &nextId); break;
            case 2: listAll(records, count);                  break;
            case 3: searchById(records, count);               break;
            case 4: filterByDistrict(records, count);         break;
            case 5: showSorted(records, count, 1);            break;
            case 6: showSorted(records, count, 0);            break;
            case 7: monthlyReport(records, count);            break;
            case 8: editById(records, count);                 break;
            case 9: deleteMeasurement(records, &count);       break;
            case 0: break;
        }
    } while (choice != 0);

    if (saveToFile(records, count))       /* Ш8: гарахдаа хадгална */
        printf("%d хэмжилт \"%s\" файлд хадгалагдлаа. Баяртай!\n", count, DATA_FILE);
    else
        printf("Алдаа: \"%s\" файлд хадгалж чадсангүй!\n", DATA_FILE);
    return 0;
}

/* ====================== Оролт ба шалгалт (Ш9) ====================== */

/* Нэг мөр уншаад бүхэл тоо мөн эсэх, [min, max] дотор эсэхийг шалгана.
   Үсэг, хоосон мөр, хэт том тоо орж ирвэл дахин асууна. */
int readInt(const char *prompt, int min, int max) {
    char line[64];
    char *end;
    long value;

    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof line, stdin) == NULL)
            return min;                   /* оролт дууссан (EOF) */
        if (strchr(line, '\n') == NULL) { /* хэт урт мөрийн үлдэгдлийг хаяна */
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { }
        }
        value = strtol(line, &end, 10);
        while (*end == ' ' || *end == '\t') end++;
        if (end == line || (*end != '\n' && *end != '\0'))
            printf("  Алдаа: Тоо оруулна уу!\n");
        else if (value < min || value > max)
            printf("  Алдаа: %d-%d хооронд тоо оруулна уу!\n", min, max);
        else
            return (int)value;
    }
}

/* readInt-тэй ижил, бутархай тоо уншина */
float readFloat(const char *prompt, float min, float max) {
    char line[64];
    char *end;
    double value;

    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof line, stdin) == NULL)
            return min;
        if (strchr(line, '\n') == NULL) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { }
        }
        value = strtod(line, &end);
        while (*end == ' ' || *end == '\t') end++;
        if (end == line || (*end != '\n' && *end != '\0'))
            printf("  Алдаа: Тоо оруулна уу!\n");
        else if (value < min || value > max)
            printf("  Алдаа: Утга %.0f-%.0f хооронд байх ёстой!\n", min, max);
        else
            return (float)value;
    }
}

/* Нэг мөр текст уншиж, төгсгөлийн '\n'-ийг арилгана */
void readText(const char *prompt, char *buffer, int size) {
    printf("%s", prompt);
    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }
    if (strchr(buffer, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    buffer[strcspn(buffer, "\n")] = '\0';
}

/* Огноог зөв формат (YYYY-MM-DD) орж иртэл асууна */
void readDate(const char *prompt, char *date) {
    char line[32];
    while (1) {
        readText(prompt, line, sizeof line);
        if (isValidDate(line)) {
            strcpy(date, line);           /* Ш4: strcpy */
            return;
        }
        if (feof(stdin)) {                /* оролт дууссан бол огноог хоосон үлдээхгүй */
            strcpy(date, "2000-01-01");
            return;
        }
        printf("  Алдаа: Огноог YYYY-MM-DD хэлбэрээр зөв оруулна уу (ж: 2026-12-09)!\n");
    }
}

/* "2026-12-09" маягийн огноо зөв эсэх: урт, зураас, цифр, сар, өдөр */
int isValidDate(const char *date) {
    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int year, month, day, i;

    if (strlen(date) != 10 || date[4] != '-' || date[7] != '-')   /* Ш4: strlen */
        return 0;
    for (i = 0; i < 10; i++)
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9'))
            return 0;
    sscanf(date, "%d-%d-%d", &year, &month, &day);
    if (year < 2000 || year > 2100 || month < 1 || month > 12)
        return 0;
    if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)
        daysInMonth[1] = 29;              /* өндөр жил */
    return day >= 1 && day <= daysInMonth[month - 1];
}

/* "2026-12" маягийн сар зөв эсэх: ард нь "-01" залгаад огноо болгож шалгана */
int isValidMonth(const char *month) {
    char date[DATE_LEN];
    if (strlen(month) != 7)
        return 0;
    strcpy(date, month);
    strcat(date, "-01");                  /* Ш4: strcat */
    return isValidDate(date);
}

/* Дүүргийн жагсаалтаас дугаараар сонгуулна (кирилл бичих шаардлагагүй) */
int chooseDistrict(void) {
    int i;
    for (i = 0; i < DISTRICT_COUNT; i++)
        printf("  %d. %s\n", i + 1, DISTRICTS[i]);
    return readInt("Дүүргийн дугаар: ", 1, DISTRICT_COUNT) - 1;
}

/* ============================== Хэвлэх ============================== */

void showMenu(void) {
    printf("\n===== АГААРЫН ЧАНАРЫН МЭДЭЭЛЛИЙН САН =====\n");
    printf("1. Шинэ хэмжилт нэмэх\n");
    printf("2. Бүх хэмжилтийг харах\n");
    printf("3. ID-аар хайх\n");
    printf("4. Дүүргээр шүүх\n");
    printf("5. Хамгийн бохир өдрүүд (PM2.5-аар эрэмбэлэх)\n");
    printf("6. Огноогоор эрэмбэлэх\n");
    printf("7. Сарын тайлан\n");
    printf("8. Хэмжилт засах\n");
    printf("9. Хэмжилт устгах\n");
    printf("0. Хадгалаад гарах\n");
}

/* Бие даалт №1-ийн AQI ангилал (хил нь доод ангилалд орно) */
const char *getAQIClass(float pm) {
    if (pm <= 50)  return "Сайн";
    if (pm <= 100) return "Дунд зэрэг";
    if (pm <= 150) return "Сөрөг нөлөөтэй";
    if (pm <= 200) return "Муу";
    return "Аюултай";
}

/* Кирилл үсэг UTF-8-д 2 байт эзэлдэг тул printf("%-15s") баганыг буруу
   тэгшилнэ. Иймд тэмдэгтийн тоог өөрөө тоолж, дутууг хоосон зайгаар нөхнө. */
void printPadded(const char *text, int width) {
    int length = 0;
    const char *p;
    for (p = text; *p != '\0'; p++)
        if (((unsigned char)*p & 0xC0) != 0x80)   /* үргэлжлэлийн байт биш */
            length++;
    printf("%s", text);
    for (; length < width; length++)
        putchar(' ');
}

void printHeader(void) {
    printf("%-5s ", "ID");
    printPadded("Дүүрэг", 16);
    printPadded("Огноо", 12);
    printf("%7s  ", "PM2.5");
    printf("Ангилал\n");
    printf("--------------------------------------------------------------\n");
}

void printRow(const Measurement *m) {
    printf("%-5d ", m->id);
    printPadded(m->district, 16);
    printf("%-12s%7.1f  %s\n", m->date, m->pm, getAQIClass(m->pm));
}

/* =============================== Файл (Ш8) =============================== */

/* Эхлэхэд файлаас ачаална. Мөр бүр: id дүүрэг огноо pm */
int loadFromFile(Measurement arr[], int *count) {
    FILE *fp = fopen(DATA_FILE, "r");
    Measurement m;
    int result;

    *count = 0;
    if (fp == NULL)
        return 0;
    while (*count < MAX_RECORDS) {
        result = fscanf(fp, "%d %39s %10s %f", &m.id, m.district, m.date, &m.pm);
        if (result != 4) {
            if (result != EOF)
                printf("Анхаар: файлын %d-р мөр гэмтэлтэй тул уншилтыг зогсоолоо.\n", *count + 1);
            break;
        }
        if (m.pm < 0 || m.pm > 500 || !isValidDate(m.date))
            continue;                     /* буруу утгатай мөрийг алгасна */
        arr[*count] = m;
        (*count)++;
    }
    fclose(fp);
    return 1;
}

/* Гарахад бүх бичлэгийг файлд дахин бичнэ */
int saveToFile(const Measurement arr[], int count) {
    FILE *fp = fopen(DATA_FILE, "w");
    int i;
    if (fp == NULL)
        return 0;
    for (i = 0; i < count; i++)
        fprintf(fp, "%d %s %s %.1f\n", arr[i].id, arr[i].district, arr[i].date, arr[i].pm);
    fclose(fp);
    return 1;
}

/* Шинэ ID = одоо байгаа хамгийн том ID + 1 */
int getNextId(const Measurement arr[], int count) {
    int i, maxId = 0;
    for (i = 0; i < count; i++)
        if (arr[i].id > maxId)
            maxId = arr[i].id;
    return maxId + 1;
}

/* =========================== Үндсэн үйлдлүүд =========================== */

/* Ш7: массив болон count, nextId-г заагчаар авч өөрчилнө */
void addMeasurement(Measurement arr[], int *count, int *nextId) {
    Measurement *m;
    if (*count >= MAX_RECORDS) {
        printf("Сан дүүрсэн байна (%d бичлэг).\n", MAX_RECORDS);
        return;
    }
    m = &arr[*count];
    m->id = *nextId;
    printf("Дүүрэг сонгоно уу:\n");
    strcpy(m->district, DISTRICTS[chooseDistrict()]);
    readDate("Огноо (YYYY-MM-DD): ", m->date);
    m->pm = readFloat("PM2.5 (0-500): ", 0, 500);
    (*count)++;
    (*nextId)++;
    printf("Нэмэгдлээ: ID %d, %s, %s, PM2.5 = %.1f (%s)\n",
           m->id, m->district, m->date, m->pm, getAQIClass(m->pm));
}

void listAll(const Measurement arr[], int count) {
    int i;
    if (count == 0) {
        printf("Хэмжилт алга байна.\n");
        return;
    }
    printf("\n--- Бүх хэмжилт (%d) ---\n", count);
    printHeader();
    for (i = 0; i < count; i++)
        printRow(&arr[i]);
}

/* Ш6: РЕКУРСИВ хайлт. Массивын сүүлийн элементийг шалгаад,
   таарахгүй бол үлдсэн n-1 элемент дээр өөрийгөө дахин дуудна.
   Суурь тохиолдол: n == 0 бол олдсонгүй (-1). */
int findById(const Measurement arr[], int n, int id) {
    if (n == 0)
        return -1;
    if (arr[n - 1].id == id)
        return n - 1;
    return findById(arr, n - 1, id);
}

void searchById(const Measurement arr[], int count) {
    int id = readInt("Хайх ID: ", 1, 1000000);
    int index = findById(arr, count, id);
    if (index == -1) {
        printf("ID %d-тэй хэмжилт олдсонгүй.\n", id);
        return;
    }
    printHeader();
    printRow(&arr[index]);
}

/* Сонгосон дүүргийн хэмжилтүүдийг strcmp-ээр шүүнэ */
void filterByDistrict(const Measurement arr[], int count) {
    int i, found = 0;
    float sum = 0;
    const char *name;

    printf("Аль дүүргийг харах вэ?\n");
    name = DISTRICTS[chooseDistrict()];
    printf("\n--- %s дүүргийн хэмжилтүүд ---\n", name);
    printHeader();
    for (i = 0; i < count; i++) {
        if (strcmp(arr[i].district, name) == 0) {   /* Ш4: strcmp */
            printRow(&arr[i]);
            sum += arr[i].pm;
            found++;
        }
    }
    if (found == 0)
        printf("Энэ дүүрэгт хэмжилт алга байна.\n");
    else
        printf("Нийт %d хэмжилт, дундаж PM2.5 = %.1f (%s)\n",
               found, sum / found, getAQIClass(sum / found));
}

/* Ш7: хоёр бичлэгийг заагчаар солино */
void swapRecords(Measurement *a, Measurement *b) {
    Measurement temp = *a;
    *a = *b;
    *b = temp;
}

/* Ш5: PM2.5-аар буурахаар эрэмбэлнэ (bubble sort, №1-ийн санаа) */
void sortByPm(Measurement arr[], int n) {
    int i, j;
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (arr[j].pm < arr[j + 1].pm)
                swapRecords(&arr[j], &arr[j + 1]);
}

/* Огноогоор өсөхөөр. YYYY-MM-DD формат тул strcmp шууд зөв дараалал өгнө. */
void sortByDate(Measurement arr[], int n) {
    int i, j;
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (strcmp(arr[j].date, arr[j + 1].date) > 0)
                swapRecords(&arr[j], &arr[j + 1]);
}

/* Эх массивын дарааллыг эвдэхгүйн тулд хуулбар дээр эрэмбэлж харуулна */
void showSorted(const Measurement arr[], int count, int byPm) {
    Measurement copy[MAX_RECORDS];
    int i, limit = count;

    if (count == 0) {
        printf("Хэмжилт алга байна.\n");
        return;
    }
    for (i = 0; i < count; i++)
        copy[i] = arr[i];
    if (byPm) {
        sortByPm(copy, count);
        limit = readInt("Хэдэн хамгийн бохир өдрийг харуулах вэ? ", 1, count);
        printf("\n--- Хамгийн бохир %d хэмжилт ---\n", limit);
    } else {
        sortByDate(copy, count);
        printf("\n--- Огноогоор эрэмбэлсэн ---\n");
    }
    printHeader();
    for (i = 0; i < limit; i++)
        printRow(&copy[i]);
}

/* Нэг сарын (YYYY-MM) хэмжилтүүдийг дүүрэг тус бүрээр нэгтгэнэ */
void monthlyReport(const Measurement arr[], int count) {
    char month[16];
    int i, d, total = 0, worst = -1;
    int classCount[5] = {0, 0, 0, 0, 0};
    float sum = 0;
    const char *classNames[5] = {"Сайн", "Дунд зэрэг", "Сөрөг нөлөөтэй", "Муу", "Аюултай"};

    while (1) {
        readText("Сар (YYYY-MM, ж: 2026-12): ", month, sizeof month);
        if (isValidMonth(month) || feof(stdin))
            break;
        printf("  Алдаа: YYYY-MM хэлбэрээр оруулна уу!\n");
    }

    printf("\n--- %s сарын тайлан ---\n", month);
    printPadded("Дүүрэг", 16);
    printf("  Тоо    Дундаж      Дээд\n");    /* кирилл тул тэгшлэлтийг гараар тааруулсан */
    for (d = 0; d < DISTRICT_COUNT; d++) {
        int n = 0;
        float dSum = 0, dMax = 0;
        for (i = 0; i < count; i++) {
            if (strncmp(arr[i].date, month, 7) == 0 && strcmp(arr[i].district, DISTRICTS[d]) == 0) {
                n++;
                dSum += arr[i].pm;
                if (arr[i].pm > dMax) dMax = arr[i].pm;
            }
        }
        if (n > 0) {
            printPadded(DISTRICTS[d], 16);
            printf("%5d %9.1f %9.1f\n", n, dSum / n, dMax);
        }
    }
    for (i = 0; i < count; i++) {
        if (strncmp(arr[i].date, month, 7) != 0)
            continue;
        total++;
        sum += arr[i].pm;
        if (worst == -1 || arr[i].pm > arr[worst].pm)
            worst = i;
        for (d = 0; d < 5; d++)
            if (strcmp(getAQIClass(arr[i].pm), classNames[d]) == 0)
                classCount[d]++;
    }
    if (total == 0) {
        printf("Энэ сард хэмжилт алга байна.\n");
        return;
    }
    printf("\nНийт хэмжилт: %d, сарын дундаж PM2.5: %.1f (%s)\n",
           total, sum / total, getAQIClass(sum / total));
    printf("Хамгийн бохир: %s, %s, PM2.5 = %.1f\n",
           arr[worst].date, arr[worst].district, arr[worst].pm);
    printf("Ангиллаар:");
    for (d = 0; d < 5; d++)
        printf(" %s %d%s", classNames[d], classCount[d], d < 4 ? "," : "\n");
}

/* Ш7: нэг бичлэгийг заагчаар авч шууд өөрчилнө */
void editMeasurement(Measurement *m) {
    int field;
    printf("Юуг засах вэ? 1. Дүүрэг  2. Огноо  3. PM2.5\n");
    field = readInt("Сонголт: ", 1, 3);
    switch (field) {
        case 1: strcpy(m->district, DISTRICTS[chooseDistrict()]); break;
        case 2: readDate("Шинэ огноо (YYYY-MM-DD): ", m->date);  break;
        case 3: m->pm = readFloat("Шинэ PM2.5 (0-500): ", 0, 500); break;
    }
    printf("Засагдлаа:\n");
    printHeader();
    printRow(m);
}

void editById(Measurement arr[], int count) {
    int id = readInt("Засах хэмжилтийн ID: ", 1, 1000000);
    int index = findById(arr, count, id);
    if (index == -1)
        printf("ID %d-тэй хэмжилт олдсонгүй.\n", id);
    else
        editMeasurement(&arr[index]);
}

/* Устгасан бичлэгийн араас байгааг нэг байр урагш шилжүүлнэ */
void deleteMeasurement(Measurement arr[], int *count) {
    int id = readInt("Устгах хэмжилтийн ID: ", 1, 1000000);
    int index = findById(arr, *count, id);
    int i;
    if (index == -1) {
        printf("ID %d-тэй хэмжилт олдсонгүй.\n", id);
        return;
    }
    printRow(&arr[index]);
    if (readInt("Устгах уу? (1 = Тийм, 0 = Үгүй): ", 0, 1) == 0) {
        printf("Цуцаллаа.\n");
        return;
    }
    for (i = index; i < *count - 1; i++)
        arr[i] = arr[i + 1];
    (*count)--;
    printf("ID %d устгагдлаа.\n", id);
}
