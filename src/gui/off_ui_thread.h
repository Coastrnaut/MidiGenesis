#pragma once
// MG-547: keeping provider requests off the UI thread for actions that return their result synchronously (the model
// manager's Test connection, the provider studio's check). autocreator.md section 4: the UI thread only paints and
// processes input. The guarded transport refuses on the registered UI thread (net.ui_thread), so these actions run
// their request on a short-lived worker thread while the UI thread keeps processing events (user input excluded, so
// the action cannot be started twice) until the worker returns. MG-4443: an action that shows a Cancel button and turns its
// own controls off passes QEventLoop::AllEvents, so the person can press Cancel and use the window. Callbacks that touch widgets (budget approval, account
// notices) are wrapped with onThreadOf() and run on the widget's thread while the worker waits.
#include <QEventLoop>
#include <QMetaObject>
#include <QObject>
#include <QThread>
#include <atomic>
#include <exception>
#include <functional>
#include <optional>
#include <thread>
#include <type_traits>
#include <utility>

namespace mg::gui {

template <class T>
T runOffUiThread(const std::function<T()>& work, QEventLoop::ProcessEventsFlags meanwhile = QEventLoop::ExcludeUserInputEvents) {
    std::optional<T> out;
    std::exception_ptr failure;
    std::atomic<bool> done{false};
    QEventLoop loop;
    std::thread worker([&] {
        try {
            out.emplace(work());
        } catch (...) {
            failure = std::current_exception();
        }
        done = true;
        QMetaObject::invokeMethod(&loop, &QEventLoop::quit, Qt::QueuedConnection);
    });
    while (!done.load()) loop.exec(meanwhile);
    worker.join();
    if (failure) std::rethrow_exception(failure);
    return std::move(*out);
}

// A callback that, called from another thread, runs on `context`'s thread and waits for it (directly when already
// there). `context` must outlive every call.
template <class R, class... A>
std::function<R(A...)> onThreadOf(QObject* context, std::function<R(A...)> f) {
    if (!f) return f;
    return [context, f = std::move(f)](A... args) -> R {
        if (QThread::currentThread() == context->thread()) return f(args...);
        if constexpr (std::is_void_v<R>) {
            QMetaObject::invokeMethod(context, [&] { f(args...); }, Qt::BlockingQueuedConnection);
        } else {
            R result{};
            QMetaObject::invokeMethod(context, [&] { result = f(args...); }, Qt::BlockingQueuedConnection);
            return result;
        }
    };
}

}  // namespace mg::gui
