#include "configuration_archive_internal.h"
#include <LittleFS.h>

namespace archive_detail
{
void collect_files(
    const char *path, std::vector<String> &files)
{
    fs::File directory = LittleFS.open(path, "r");
    if (!directory || !directory.isDirectory())
    {
        directory.close();
        return;
    }
    fs::File entry = directory.openNextFile();
    while (entry)
    {
        const String entry_path = entry.path();
        const bool directory_entry = entry.isDirectory();
        entry.close();
        const char *name =
            strrchr(entry_path.c_str(), '/');
        name = name ? name + 1 : entry_path.c_str();
        if (name[0] != '.')
        {
            if (directory_entry)
                collect_files(entry_path.c_str(), files);
            else
                files.push_back(entry_path);
        }
        entry = directory.openNextFile();
    }
    directory.close();
}

void remove_tree(const char *path)
{
    fs::File entry = LittleFS.open(path, "r");
    if (!entry)
        return;
    if (!entry.isDirectory())
    {
        entry.close();
        LittleFS.remove(path);
        return;
    }
    entry.close();

    std::vector<String> children;
    fs::File directory = LittleFS.open(path, "r");
    fs::File child = directory.openNextFile();
    while (child)
    {
        children.push_back(child.path());
        child.close();
        child = directory.openNextFile();
    }
    directory.close();
    for (const String &item : children)
        remove_tree(item.c_str());
    LittleFS.rmdir(path);
}

void collect_root_floppies(
    std::vector<String> &files)
{
    fs::File root = LittleFS.open("/", "r");
    if (!root || !root.isDirectory())
    {
        root.close();
        return;
    }
    fs::File entry = root.openNextFile();
    while (entry)
    {
        const String path = entry.path();
        const bool regular = !entry.isDirectory();
        entry.close();
        const char *name = strrchr(path.c_str(), '/');
        name = name ? name + 1 : path.c_str();
        if (regular && is_floppy_name(name))
            files.push_back(path);
        entry = root.openNextFile();
    }
    root.close();
}

// Staging and rollback files are flat, indexed by validated archive order.
// Never use a client-supplied path inside the transaction directory.
String transaction_file(const char *prefix, size_t index)
{
    return String(kRestoreRoot) + "/" + prefix + String(static_cast<unsigned>(index));
}

// Preview and journal preparation must agree on what can be replaced.
// Check again when preparing the journal: a preview reserves nothing.
bool restore_file_target(const String &path, bool &exists)
{
    if (!path.length())
        return false;
    exists = LittleFS.exists(path.c_str());
    if (!exists)
        return true;
    File file = LittleFS.open(path.c_str(), "r");
    return file && !file.isDirectory();
}

String restore_destination(const String &name)
{
    if (name.length() >= 160 || name.length() != strlen(name.c_str()) ||
        !valid_relative_path(name.c_str()))
        return {};
    if (name == kRomEntry)
        return kRomPath;
    if (name.startsWith(kFloppyPrefix))
    {
        const String disk = name.substring(strlen(kFloppyPrefix));
        return is_floppy_name(disk.c_str()) ? String("/") + disk : String();
    }
    if (name.startsWith(kDownloadedPrefix) ||
        name.startsWith(kLoadingPrefix) ||
        name.startsWith("clockface/") ||
        name.startsWith("screensaver/"))
        return String("/") + name;
    return {};
}

} // namespace archive_detail
