// embed.cpp - packs text files into one C++ file, so the app carries its lessons
// inside itself. Usage: embed LESSON lessons/*.cpp > build/lessons_data.cpp
#include <cstdio>
#include <cstring>

int main(int argc, char** argv) {
    printf("#include \"../engine/learn/lesson.h\"\nconst LessonFile %s_FILES[] = {\n", argv[1]);
    for (int i = 2; i < argc; i++) {
        const char* slash = strrchr(argv[i], '/');
        const char* base = slash ? slash + 1 : argv[i];
        printf("{\"%.*s\", \"", (int)(strrchr(base, '.') - base), base);
        FILE* f = fopen(argv[i], "rb");
        if (!f) return 1;
        for (int c = fgetc(f); c != EOF; c = fgetc(f)) {
            if (c == '\n') printf("\\n\"\n\"");
            else if (c == '"' || c == '\\') printf("\\%c", c);
            else if (c < 32 || c > 126) printf("\\%03o", c);
            else putchar(c);
        }
        fclose(f);
        printf("\"},\n");
    }
    printf("};\nconst int %s_COUNT = %d;\n", argv[1], argc - 2);
    return 0;
}
