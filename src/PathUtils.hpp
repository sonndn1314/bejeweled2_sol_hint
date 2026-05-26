#ifndef PATH_UTILS_H
#define PATH_UTILS_H

#include <algorithm>
#include <string>
#include <sys/stat.h>
#include <vector>
using namespace std;

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <dirent.h>
#include <unistd.h>
#endif

namespace PathUtils {

inline string normalizeSeparators(const string& path) {
    string result = path;
#ifdef _WIN32
    replace(result.begin(), result.end(), '/', '\\');
#else
    replace(result.begin(), result.end(), '\\', '/');
#endif
    return result;
}

inline bool exists(const string& path) {
#ifdef _WIN32
    struct _stat info;
    return _stat(path.c_str(), &info) == 0;
#else
    struct stat info;
    return stat(path.c_str(), &info) == 0;
#endif
}

inline bool isDirectory(const string& path) {
#ifdef _WIN32
    struct _stat info;
    if (_stat(path.c_str(), &info) != 0) return false;
    return (info.st_mode & _S_IFDIR) != 0;
#else
    struct stat info;
    if (stat(path.c_str(), &info) != 0) return false;
    return S_ISDIR(info.st_mode);
#endif
}

inline bool isRegularFile(const string& path) {
#ifdef _WIN32
    struct _stat info;
    if (_stat(path.c_str(), &info) != 0) return false;
    return (info.st_mode & _S_IFREG) != 0;
#else
    struct stat info;
    if (stat(path.c_str(), &info) != 0) return false;
    return S_ISREG(info.st_mode);
#endif
}

inline string parentPath(const string& path) {
    string normalized = normalizeSeparators(path);
    string::size_type pos = normalized.find_last_of("/\\");
    if (pos == string::npos) return "";
    if (pos == 0) return normalized.substr(0, 1);
    return normalized.substr(0, pos);
}

inline string filename(const string& path) {
    string normalized = normalizeSeparators(path);
    string::size_type pos = normalized.find_last_of("/\\");
    if (pos == string::npos) return normalized;
    return normalized.substr(pos + 1);
}

inline string extension(const string& path) {
    string name = filename(path);
    string::size_type pos = name.find_last_of('.');
    if (pos == string::npos) return "";
    return name.substr(pos);
}

inline string stem(const string& path) {
    string name = filename(path);
    string::size_type pos = name.find_last_of('.');
    if (pos == string::npos) return name;
    return name.substr(0, pos);
}

inline string join(const string& a, const string& b) {
    if (a.empty()) return b;
    string left = normalizeSeparators(a);
#ifdef _WIN32
    const char sep = '\\';
#else
    const char sep = '/';
#endif
    if (left[left.size() - 1] == sep) return left + b;
    return left + sep + b;
}

inline string replaceExtension(const string& path, const string& newExt) {
    string normalized = normalizeSeparators(path);
    string::size_type slashPos = normalized.find_last_of("/\\");
    string::size_type dotPos = normalized.find_last_of('.');
    if (dotPos == string::npos || (slashPos != string::npos && dotPos < slashPos)) {
        return normalized + newExt;
    }
    return normalized.substr(0, dotPos) + newExt;
}

inline bool createDirectories(const string& path) {
    if (path.empty()) return true;
    string normalized = normalizeSeparators(path);
    if (exists(normalized)) return isDirectory(normalized);

    string current;
    for (size_t i = 0; i < normalized.size(); ++i) {
        char ch = normalized[i];
        current.push_back(ch);
        bool isSep = (ch == '\\' || ch == '/');
        bool atEnd = (i + 1 == normalized.size());
        bool shouldCreate = atEnd || isSep;
        if (!shouldCreate) continue;

        if (!current.empty() &&
            (current[current.size() - 1] == '\\' || current[current.size() - 1] == '/') &&
            current.size() > 1) {
#ifdef _WIN32
            if (current.size() <= 3 && current[1] == ':') continue;
#else
            if (current.size() == 1) continue;
#endif
            current.erase(current.size() - 1);
        }
        if (current.empty()) continue;
        if (current.size() == 2 && current[1] == ':') continue;
        if (!exists(current)) {
#ifdef _WIN32
            if (_mkdir(current.c_str()) != 0 && !exists(current)) return false;
#else
            if (mkdir(current.c_str(), 0755) != 0 && !exists(current)) return false;
#endif
        }
    }
    return exists(normalized) && isDirectory(normalized);
}

inline vector<string> listFiles(const string& dirPath) {
    vector<string> files;
#ifdef _WIN32
    string pattern = join(dirPath, "*");

    WIN32_FIND_DATAA data;
    HANDLE handle = FindFirstFileA(pattern.c_str(), &data);
    if (handle == INVALID_HANDLE_VALUE) return files;

    do {
        const char* name = data.cFileName;
        if (string(name) == "." || string(name) == "..") continue;
        if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
        files.push_back(join(dirPath, name));
    } while (FindNextFileA(handle, &data));

    FindClose(handle);
#else
    DIR* dir = opendir(dirPath.c_str());
    if (dir == NULL) return files;

    struct dirent* entry = NULL;
    while ((entry = readdir(dir)) != NULL) {
        string name = entry->d_name;
        if (name == "." || name == "..") continue;
        string fullPath = join(dirPath, name);
        if (!isRegularFile(fullPath)) continue;
        files.push_back(fullPath);
    }

    closedir(dir);
#endif
    sort(files.begin(), files.end());
    return files;
}

}  // namespace PathUtils

#endif