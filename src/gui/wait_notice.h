#pragma once
// MG-4822: a request that the program holds back after a rate limit must not look like a request that is running. While it is held,
// the status says for how many seconds and that nothing has left; when it leaves, the text from before is back. The
// owner calls stop() before it cancels and when the request has ended. Used on the window's thread only.
#include <QString>
#include <QTimer>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>

#include "midigenesis/ai/provider.h"

namespace mg::gui {

// How long the request now with `provider` still waits here, in milliseconds; 0 when it doesn't wait or the provider is gone.
inline std::function<std::int64_t()> waitOf(const std::shared_ptr<ai::ModelProvider>& provider) {
    return [weak = std::weak_ptr<ai::ModelProvider>(provider)]() -> std::int64_t {
        const auto p = weak.lock();
        return p ? p->waitBeforeSendMs() : 0;
    };
}

class WaitNotice {
public:
    WaitNotice(std::function<QString()> status, std::function<void(const QString&)> show, std::function<QString(int seconds)> text)
        : status_(std::move(status)), show_(std::move(show)), text_(std::move(text)) {
        timer_.setInterval(100);
        QObject::connect(&timer_, &QTimer::timeout, &timer_, [this] { look(); });
    }
    // The status shown now is that of the request; call it right after that text is set.
    void follow(std::function<std::int64_t()> waitMs) {
        waitMs_ = std::move(waitMs);
        asked_ = status_();
        shown_ = asked_;
        timer_.start();
    }
    void stop() { timer_.stop(); }

private:
    void look() {
        if (const QString s = status_(); s != shown_) asked_ = shown_ = s;  // something else was said meanwhile: that is the text to go back to
        const std::int64_t ms = waitMs_();
        const QString now = ms > 0 ? text_(static_cast<int>((ms + 999) / 1000)) : asked_;
        if (now == shown_) return;
        shown_ = now;
        show_(now);
    }
    std::function<QString()> status_;
    std::function<void(const QString&)> show_;
    std::function<QString(int)> text_;
    std::function<std::int64_t()> waitMs_;
    QString asked_, shown_;
    QTimer timer_;
};

}  // namespace mg::gui
