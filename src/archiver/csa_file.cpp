#include <csa_common.h>
#include <csa_file.h>
#include <algorithm>
#include <stdexcept>

static void addFile(FileIndex &index, const fs::path &path, bool dir) {
    string name = path.generic_u8string();
    if (dir && name.back() != '/')
        name += '/';
    auto &entry = index[name];
    entry.esize = dir ? 0 : fs::file_size(path);
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA data;
    SYSTEMTIME st;
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) ||
        !FileTimeToSystemTime(&data.ftLastWriteTime, &st))
        throw std::runtime_error("Cannot read attributes of " + name);
    entry.edate = st.wYear * 10000000000LL + st.wMonth * 100000000LL + st.wDay * 1000000 +
                  st.wHour * 10000 + st.wMinute * 100 + st.wSecond;
    entry.eattr = 'w' + (int64_t(data.dwFileAttributes) << 8);
#else
    struct stat sb;
    if (stat(path.c_str(), &sb))
        throw std::runtime_error("Cannot stat " + name);
    entry.edate = decimal_time(sb.st_mtime);
    entry.eattr = 'u' + (int64_t(sb.st_mode) << 8);
#endif
}

void scan(FileIndex &index, const fs::path &path, bool recurse) {
#ifdef _WIN32
    if (path.filename().wstring().find_first_of(L"*?") != std::wstring::npos) {
        WIN32_FIND_DATAW data;
        HANDLE h = FindFirstFileW(path.c_str(), &data);
        if (h == INVALID_HANDLE_VALUE)
            throw std::runtime_error("No match for " + path.u8string());
        vector<fs::path> matches;
        do {
            fs::path name(data.cFileName);
            if (name != "." && name != "..")
                matches.push_back(path.parent_path() / name);
        } while (FindNextFileW(h, &data));
        FindClose(h);
        for (const auto &match : matches)
            scan(index, match, recurse);
        return;
    }
#endif
    auto status = fs::symlink_status(path);
    if (!fs::exists(status))
        throw std::runtime_error("No such file or directory: " + path.u8string());
    if (fs::is_regular_file(status))
        addFile(index, path, false);
    if (!fs::is_directory(status))
        return;
    addFile(index, path, true);
    if (recurse)
        for (const auto &child : fs::directory_iterator(path))
            scan(index, child.path(), true);
}

fs::path outputPath(const fs::path &root, const string &name) {
    string relative = name;
    std::replace(relative.begin(), relative.end(), '\\', '/');
    if (relative.size() >= 2 && relative[1] == ':')
        relative[1] = '/';

    fs::path path = root;
    for (const auto &part : fs::u8path(relative).relative_path()) {
        if (part.empty() || part == ".")
            continue;
        if (part == ".." || part.has_root_path())
            throw std::runtime_error("Invalid archive path: " + name);
        path /= part;
        if (fs::is_symlink(fs::symlink_status(path)))
            throw std::runtime_error("Refusing to extract through symlink: " + name);
    }
    return path;
}

void restoreAttributes(const fs::path &path, const FileEntry &entry) {
#ifdef _WIN32
    HANDLE out = CreateFileW(path.c_str(), FILE_WRITE_ATTRIBUTES, 0, NULL, OPEN_EXISTING,
                             FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (out != INVALID_HANDLE_VALUE) {
        setDate(out, entry.edate);
        CloseHandle(out);
    }
    if ((entry.eattr & 255) == 'w')
        SetFileAttributesW(path.c_str(), entry.eattr >> 8);
#else
    if (entry.edate > 0) {
        utimbuf times = {time(nullptr), unix_time(entry.edate)};
        utime(path.c_str(), &times);
    }
    if ((entry.eattr & 255) == 'u')
        chmod(path.c_str(), (entry.eattr >> 8) & 0777);
#endif
}
