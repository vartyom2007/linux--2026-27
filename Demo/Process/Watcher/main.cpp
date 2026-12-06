#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <vector>
#include <cstring>
#include <ctime>
#include <cstdlib>

#include <unistd.h>
#include <fcntl.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <dirent.h>

const std::string ROOT = "/tmp/very_corrupted_files";
const std::string LOG = "/tmp/very_corrupted_files_watch.txt";

int inotify_fd;
std::ofstream logFile;

std::map<int, std::string> watches;
std::map<uint32_t, std::string> movedDirs;

const uint32_t MASK =
    IN_CREATE | IN_DELETE |
    IN_MODIFY | IN_ACCESS |
    IN_ATTRIB | IN_MOVED_FROM |
    IN_MOVED_TO | IN_DELETE_SELF |
    IN_MOVE_SELF;

void logEvent(const std::string& type,
              const std::string& path)
{
    time_t now = time(nullptr);
    struct tm tm;

    localtime_r(&now, &tm);

    char timestamp[32];
    strftime(timestamp, sizeof(timestamp),
             "%Y-%m-%d %H:%M:%S", &tm);

    std::string name = path.substr(ROOT.size());

    if (!name.empty() && name[0] == '/')
        name.erase(0, 1);

    logFile << "[" << timestamp << "] "
            << type << " " << name << std::endl;
}

// Добавление директории в наблюдение
void addWatch(const std::string& path)
{
    int wd = inotify_add_watch(
        inotify_fd,
        path.c_str(),
        MASK
    );

    if (wd >= 0)
        watches[wd] = path;
}

// Рекурсивное добавление директорий
void addWatchRecursive(const std::string& path)
{
    struct stat st;

    if (lstat(path.c_str(), &st) == -1)
        return;

    if (!S_ISDIR(st.st_mode))
        return;

    addWatch(path);

    DIR* dir = opendir(path.c_str());

    if (!dir)
        return;

    struct dirent* entry;

    while ((entry = readdir(dir)) != nullptr)
    {
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        std::string child =
            path + "/" + entry->d_name;

        struct stat childStat;

        if (lstat(child.c_str(), &childStat) == 0 &&
            S_ISDIR(childStat.st_mode))
        {
            addWatchRecursive(child);
        }
    }

    closedir(dir);
}

// Обновление путей после перемещения директории
void updatePaths(const std::string& oldPath,
                 const std::string& newPath)
{
    for (auto& item : watches)
    {
        std::string& path = item.second;

        if (path == oldPath ||
            path.compare(0, oldPath.size() + 1,
                         oldPath + "/") == 0)
        {
            path = newPath + path.substr(oldPath.size());
        }
    }
}

// Обработка событий
void processEvents()
{
    alignas(inotify_event) char buffer[4096];

    while (true)
    {
        int length = read(inotify_fd,
                          buffer,
                          sizeof(buffer));

        if (length <= 0)
            continue;

        int i = 0;

        while (i < length)
        {
            struct inotify_event* event =
                reinterpret_cast<struct inotify_event*>(
                    buffer + i
                );

            if (event->mask & IN_IGNORED)
            {
                watches.erase(event->wd);
                i += sizeof(inotify_event) + event->len;
                continue;
            }

            auto it = watches.find(event->wd);

            if (it == watches.end())
            {
                i += sizeof(inotify_event) + event->len;
                continue;
            }

            std::string path = it->second;

            if (event->len && event->name[0] != '\0')
                path += "/" + std::string(event->name);

            bool isDir = event->mask & IN_ISDIR;

            if (event->mask & IN_CREATE)
            {
                logEvent("CREATE", path + (isDir ? "/" : ""));

                if (isDir)
                    addWatchRecursive(path);
            }

            if (event->mask & IN_DELETE)
                logEvent("DELETE", path + (isDir ? "/" : ""));

            if (event->mask & IN_MODIFY)
                logEvent("MODIFY", path);

            if (event->mask & IN_ACCESS)
                logEvent("ACCESS", path);

            if (event->mask & IN_ATTRIB)
                logEvent("ATTRIB", path);

            if (event->mask & IN_MOVED_FROM)
            {
                logEvent("MOVED_FROM",
                         path + (isDir ? "/" : ""));

                if (isDir)
                    movedDirs[event->cookie] = path;
            }

            if (event->mask & IN_MOVED_TO)
            {
                logEvent("MOVED_TO",
                         path + (isDir ? "/" : ""));

                if (isDir)
                {
                    auto moved = movedDirs.find(event->cookie);

                    if (moved != movedDirs.end())
                    {
                        updatePaths(moved->second, path);
                        movedDirs.erase(moved);
                    }

                    addWatchRecursive(path);
                }
            }

            i += sizeof(inotify_event) + event->len;
        }
    }
}

// Запуск в режиме демона
void daemonize()
{
    pid_t pid = fork();

    if (pid < 0)
        exit(1);

    if (pid > 0)
        exit(0);

    if (setsid() < 0)
        exit(1);

    pid = fork();

    if (pid < 0)
        exit(1);

    if (pid > 0)
        exit(0);

    umask(0);
    chdir("/");

    for (int fd = 0; fd < sysconf(_SC_OPEN_MAX); fd++)
        close(fd);

    int nullFd = open("/dev/null", O_RDWR);

    if (nullFd >= 0)
    {
        dup2(nullFd, STDIN_FILENO);
        dup2(nullFd, STDOUT_FILENO);
        dup2(nullFd, STDERR_FILENO);

        if (nullFd > 2)
            close(nullFd);
    }
}

int main()
{
    daemonize();

    inotify_fd = inotify_init1(IN_CLOEXEC);

    if (inotify_fd < 0)
        return 1;

    logFile.open(LOG, std::ios::app);

    if (!logFile.is_open())
        return 1;

    addWatchRecursive(ROOT);

    processEvents();

    return 0;
}
