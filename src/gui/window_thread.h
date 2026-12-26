#pragma once
// MG-4749: asks something of the window from a run's thread. The window's song is read and written only in the window's thread.
#include <QCoreApplication>
#include <QThread>
#include <atomic>
#include <chrono>
#include <functional>
#include <future>
#include <memory>

namespace mg::gui {

// Runs `f` in the window's thread and waits for its answer. `closing` is set there by the object that `f` uses, before it waits
// for the run's thread or goes away. From then on `f` doesn't run any more and the answer is `closed`.
template <class T>
T inWindowThread(const std::shared_ptr<std::atomic<bool>>& closing, std::function<T()> f, T closed) {
    if (QThread::currentThread() == qApp->thread()) return *closing ? closed : f();
    auto done = std::make_shared<std::promise<T>>();
    auto answer = done->get_future();
    QMetaObject::invokeMethod(qApp, [done, closing, closed, f = std::move(f)] { done->set_value(*closing ? closed : f()); }, Qt::QueuedConnection);
    while (answer.wait_for(std::chrono::milliseconds(20)) != std::future_status::ready)
        if (*closing) return closed;
    return answer.get();
}

}  // namespace mg::gui
