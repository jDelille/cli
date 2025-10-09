#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <libgen.h>
#include <ctype.h>
#include <stdbool.h>

// Check if a file exists 
bool file_exists(const char *path) {
    return access(path, F_OK) == 0;
}

// Convert Windows-style paths to WSL/Linux-style paths. (C:\...) --> (/mnt/c/...)
void convert_windows_path_to_wsl(char *path) {
    if (strlen(path) >= 3 && path[1] == ':' && (path[2] == '\\' || path[2] == '/')) {
        char temp[512];
        snprintf(temp, sizeof(temp), "/mnt/%c/%s", tolower(path[0]), path + 3);
        strncpy(path, temp, 512);
    }
    // Replace backslashes with forward slashes
    for (char *p = path; *p; ++p) if (*p == '\\') *p = '/';
}

// Ensure that the .templates directory exists. if not then create
bool ensure_templates_dir(void) {
    return access(".templates", F_OK) == 0 || mkdir(".templates", 0700) == 0;
}

// Extract the filename from a path
char *get_filename(const char *path) {
    char *copy = strdup(path);
    char *name = basename(copy);
    char *result = strdup(name);
    free(copy);
    return result;
}

// Copy a file from src to dst
bool copy_file(const char *src, const char *dst) {
    FILE *in = fopen(src, "r");
    if (!in) { perror("Error opening source"); return false; }
    FILE *out = fopen(dst, "w");
    if (!out) { perror("Error creating dest"); fclose(in); return false; }

    char buf[1024];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0)
        fwrite(buf, 1, n, out);

    fclose(in);
    fclose(out);
    return true;
}

// Install a template into the .templates directory
void install_template(const char *templatePath) {
    char path[512]; snprintf(path, sizeof(path), "%s", templatePath);
    convert_windows_path_to_wsl(path);
    if (!ensure_templates_dir()) return;

    if (!file_exists(path)) { printf("Error: The file %s does not exist\n", path); return; }

    char *filename = get_filename(path);
    char dest[512]; snprintf(dest, sizeof(dest), ".templates/%s", filename);
    free(filename);

    if (file_exists(dest)) { printf("Template already exists: %s\n", dest); return; }
    if (copy_file(path, dest)) printf("Installed template: %s\n", dest);
}

// Look up a placeholder's replacement value
const char* get_placeholder(const char *name, const char *keys[], const char *vals[], int n) {
    for (int i = 0; i < n; i++)
        if (strcmp(name, keys[i]) == 0) return vals[i];
    return "";
}

// Generate a new file from a template, replacing placeholders with user-provided values
void generate_file_from_template(const char *templateName, const char *newFile,
                                 const char *userFunctionName,
                                 const char *userArgs, 
                                 const char *userBody) {
    char path[512]; 
    snprintf(path, sizeof(path), ".templates/%s", templateName);

    if (!file_exists(path)) { 
        printf("Template %s not found\n", templateName); 
        return; 
    }

    FILE *in = fopen(path, "r");
    FILE *out = fopen(newFile, "w");
    if (!in || !out) { 
        perror("File error"); 
        if (in) fclose(in); 
        if (out) fclose(out); 
        return; 
    }

    // Default placeholders and replacements
    const char *placeholders[] = {"FUNCTION_NAME", "ARGS", "BODY", "FINAL"};
    const char *replacements[] = {
        userFunctionName ? userFunctionName : "",   // function name from Bison
        userArgs ? userArgs : "void",               // default to void if no args
        userBody ? userBody : "",                   // default body
        "return 0;"                                 // default final
    };
    int n = 4;

    char line[1024];
    while (fgets(line, sizeof(line), in)) {
        char buffer[4096] = "";   // Buffer to hold processed line
        char *p = line;
        while (*p) {
            char *start = strchr(p, '{');  // Find start of placeholder
            if (!start) { strcat(buffer, p); break; }
            strncat(buffer, p, start - p); // Copy text before placeholder
            char *end = strchr(start, '}'); // Find end of placeholder
            if (!end) { strcat(buffer, start); break; }

            char ph[256]; 
            strncpy(ph, start+1, end-start-1); 
            ph[end-start-1]='\0';
            strcat(buffer, get_placeholder(ph, placeholders, replacements, n)); // Replace placeholder
            p = end + 1;
        }
        fputs(buffer, out);  // Write processed line to output file
    }

    fclose(in);
    fclose(out);
    printf("Generated file: %s\n", newFile);
}