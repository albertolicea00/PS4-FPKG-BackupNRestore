#pragma once

#include "catalog.h"
#include "dump_adapter.h"
#include "i18n.h"
#include "pkgmeta.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

// One long-running operation at a time on a worker thread. The UI reads a
// snapshot every frame; only values reported by the underlying copy, BGFT or
// libdumper code are shown.
enum class OpKind { None, Backup, Dump, Install, Restore };
enum class ItemState { Queued, Running, Done, Skipped, Failed };

struct OpItem {
    OpItem() = default;
    OpItem(std::string text) : label(std::move(text)) {}
    std::string label;
    ItemState state = ItemState::Queued;
    TextId message = TextId::StQueued;
    std::string detail;
};

struct OpSnapshot {
    OpKind kind = OpKind::None;
    bool active = false;     // worker still running
    bool finished = false;   // waiting for the user to dismiss
    bool cancellable = false;
    bool cancelRequested = false;
    bool cancelled = false;
    std::string game;
    std::string package;
    TextId status = TextId::MsgPreparing;
    std::string statusDetail;
    bool percentKnown = false;
    int percent = 0;
    bool bytesKnown = false;
    std::uint64_t bytesDone = 0;
    std::uint64_t bytesTotal = 0;
    bool speedKnown = false;
    double bytesPerSecond = 0;
    bool etaKnown = false;
    std::uint64_t etaSeconds = 0;
    std::vector<OpItem> items;
    int currentItem = -1;
    std::uint64_t serial = 0;  // increments when an operation finishes

    int count(ItemState state) const;
};

struct InstallRequest {
    std::string path;
    std::string label;
    PkgKind kind = PkgKind::Other;
};

class Coordinator {
public:
    ~Coordinator();
    bool busy() const;
    OpSnapshot snapshot() const;
    // Clears a finished operation once the user has seen the result.
    void dismiss();
    void requestCancel();

    bool startBackup(std::vector<GameEntry> games, std::string usbRoot, int usbIndex);
    bool startDump(DumpRequest request);
    bool startInstall(std::vector<InstallRequest> packages, OpKind kind, std::string title);

private:
    template <typename Fn> bool launch(OpKind kind, bool cancellable, std::vector<OpItem> items, Fn work);
    void runBackup(const std::vector<GameEntry>& games, const std::string& usbRoot, int usbIndex);
    void runDump(const DumpRequest& request);
    void runInstall(const std::vector<InstallRequest>& packages);
    void setItem(int index, ItemState state, TextId message, const std::string& detail = {});
    void finish();

    mutable std::mutex mutex;
    OpSnapshot state;
    std::thread worker;
    std::atomic<bool> cancel{false};
};
