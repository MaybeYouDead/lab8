#include "DownloadData.h"

#include <array>

int addRequest(Storage& storage, const DownloadRequest& request)
{
    return static_cast<int>(storage.insert(request));
}

void seedData(Storage& storage)
{
    storage.sync_schema();
    storage.transaction([&] {
        const auto add = [&](const char* name, const char* email, const char* plan) {
            return static_cast<int>(storage.insert(Account{0, name, email, plan}));
        };
        const int orion = add("Orion", "orion@example.test", "plus");
        const int vega = add("Vega", "vega@example.test", "free");
        const int sirius = add("Sirius", "sirius@example.test", "plus");
        const int atlas = add("Atlas", "atlas@example.test", "free");
        const int nova = add("Nova", "nova@example.test", "plus");

        const std::array requests{
            DownloadRequest{0, orion, "map.geojson", 320, "done", "2026-11-01"},
            DownloadRequest{0, orion, "guide.pdf", 12, "queued", "2026-11-02"},
            DownloadRequest{0, orion, "audio.flac", 85, "done", "2026-11-03"},
            DownloadRequest{0, orion, "notes.txt", 2, "failed", "2026-11-04"},
            DownloadRequest{0, vega, "dataset.csv", 240, "queued", "2026-11-01"},
            DownloadRequest{0, vega, "poster.png", 18, "done", "2026-11-03"},
            DownloadRequest{0, vega, "backup.zip", 410, "done", "2026-11-05"},
            DownloadRequest{0, sirius, "archive.tar", 560, "done", "2026-11-02"},
            DownloadRequest{0, sirius, "song.wav", 65, "queued", "2026-11-04"},
            DownloadRequest{0, sirius, "readme.md", 1, "done", "2026-11-05"},
            DownloadRequest{0, atlas, "video.mp4", 190, "done", "2026-11-01"},
            DownloadRequest{0, atlas, "catalog.pdf", 28, "queued", "2026-11-03"},
            DownloadRequest{0, atlas, "sketch.svg", 4, "failed", "2026-11-05"},
            DownloadRequest{0, nova, "photos.zip", 150, "done", "2026-11-02"},
            DownloadRequest{0, nova, "manual.pdf", 22, "queued", "2026-11-06"},
        };
        for (const auto& request : requests) addRequest(storage, request);
        return true;
    });
}
