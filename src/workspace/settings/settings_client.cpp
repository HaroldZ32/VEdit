#include "settings_client.h"

#if defined(VEDIT_SETTINGS_HAVE_FFI)
#include "vd_ffi.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QPointer>
#include <QThread>
#include <QTimer>

#include <QByteArray>
#include <QVector>

#include <cstring>
#include <utility>
#endif

namespace vedit::workspace::settings {

namespace {
QString textOf(const QVector<Entry> &entries, const QString &key)
{
    for (const Entry &entry : entries) {
        if (entry.key == key) {
            return entry.value;
        }
    }
    return {};
}
} // namespace

SettingsClient::SettingsClient(QString path, QObject *parent)
    : QObject(parent)
    , path_(std::move(path))
{
#if defined(VEDIT_SETTINGS_HAVE_FFI)
    service_ = vd_service_create();
#endif
}

SettingsClient::~SettingsClient()
{
    delete timer_;
    timer_ = nullptr;
#if defined(VEDIT_SETTINGS_HAVE_FFI)
    vd_service_destroy(service_);
    service_ = nullptr;
#endif
}

QString SettingsClient::valueOf(const QVector<Entry> &entries, const QString &key)
{
    return textOf(entries, key);
}

void SettingsClient::setValue(QVector<Entry> *entries, const QString &key, const QString &value)
{
    for (int index = 0; index < entries->size(); ++index) {
        if (entries->at(index).key == key) {
            if (value.isEmpty()) {
                entries->removeAt(index);
            } else {
                (*entries)[index].value = value;
            }
            return;
        }
    }
    if (!value.isEmpty()) {
        entries->append(Entry{key, value});
    }
}

bool SettingsClient::ffiAvailable()
{
#if defined(VEDIT_SETTINGS_HAVE_FFI)
    return true;
#else
    return false;
#endif
}

bool SettingsClient::available() const
{
#if defined(VEDIT_SETTINGS_HAVE_FFI)
    return service_ != nullptr;
#else
    return false;
#endif
}

bool SettingsClient::busy() const
{
    return !jobs_.empty();
}

void SettingsClient::ensureTimer()
{
    if (timer_ == nullptr) {
        timer_ = new QTimer();
        timer_->setInterval(10);
        QObject::connect(timer_, &QTimer::timeout, timer_, [this]() { pollJobs(); });
    }
    if (!timer_->isActive()) {
        timer_->start();
    }
}

void SettingsClient::load(std::function<void(Snapshot)> done)
{
#if defined(VEDIT_SETTINGS_HAVE_FFI)
    if (service_ != nullptr) {
        const unsigned long long job = vd_settings_load(service_, path_.toUtf8().constData());
        if (job != 0) {
            jobs_.push_back({job, std::move(done)});
            ensureTimer();
            return;
        }
    }
#endif
    Snapshot snapshot;
    snapshot.error = available() ? QCoreApplication::translate("VEdit", "the Rust settings store rejected the path")
                                 : QCoreApplication::translate("VEdit", "this build has no vd-ffi settings ABI");
    if (done) {
        done(snapshot);
    }
}

void SettingsClient::save(const QVector<Entry> &entries, std::function<void(bool, QString)> done)
{
#if defined(VEDIT_SETTINGS_HAVE_FFI)
    if (service_ != nullptr) {
        QVector<VdSettingInput> inputs;
        inputs.reserve(entries.size());
        QVector<QByteArray> keys;
        QVector<QByteArray> values;
        keys.reserve(entries.size());
        values.reserve(entries.size());
        for (const Entry &entry : entries) {
            keys.append(entry.key.toUtf8());
            values.append(entry.value.toUtf8());
        }
        for (int index = 0; index < entries.size(); ++index) {
            VdSettingInput input{};
            input.key = keys.at(index).constData();
            input.value = values.at(index).constData();
            inputs.append(input);
        }
        const unsigned long long job = vd_settings_save(
            service_, path_.toUtf8().constData(), inputs.constData(),
            static_cast<std::size_t>(inputs.size()));
        if (job != 0) {
            jobs_.push_back({job, std::move(done)});
            ensureTimer();
            return;
        }
    }
#endif
    if (done) {
        done(false, available() ? QCoreApplication::translate("VEdit", "the Rust settings store rejected the write")
                                : QCoreApplication::translate("VEdit", "this build has no vd-ffi settings ABI"));
    }
}

void SettingsClient::pollJobs()
{
    ++poll_rounds_;
#if defined(VEDIT_SETTINGS_HAVE_FFI)
    const QPointer<SettingsClient> alive(this);
    while (!jobs_.empty()) {
        VdSettings raw{};
        const int state = vd_settings_poll(service_, jobs_.front().id, &raw);
        if (state == VD_STATUS_PENDING) {
            return;
        }
        auto done = std::move(jobs_.front().done);
        jobs_.pop_front();
        const bool ready = state == VD_STATUS_READY;
        VdError error{};
        const bool hasError = !ready && vd_service_error(service_, &error) == 1;
        if (const auto *load = std::get_if<LoadCallback>(&done)) {
            Snapshot snapshot;
            snapshot.completed = ready;
            if (ready) {
                for (std::size_t index = 0; index < raw.count; ++index) {
                    snapshot.entries.append(Entry{QString::fromUtf8(raw.items[index].key),
                                                  QString::fromUtf8(raw.items[index].value)});
                }
                for (std::size_t index = 0; index < raw.warnings.count; ++index) {
                    snapshot.warnings.append(QString::fromUtf8(raw.warnings.items[index]));
                }
            } else {
                snapshot.error = hasError ? QString::fromUtf8(error.message)
                    : QCoreApplication::translate("VEdit", "settings load failed (state %1)").arg(state);
            }
            vd_settings_free(&raw);
            if (*load) {
                (*load)(std::move(snapshot));
            }
        } else {
            vd_settings_free(&raw);
            const auto &save = std::get<SaveCallback>(done);
            if (save) {
                const QString message = ready ? QString() : hasError ? QString::fromUtf8(error.message)
                    : QCoreApplication::translate("VEdit", "settings save failed (state %1)").arg(state);
                save(ready, message);
            }
        }
        if (!alive) {
            return;
        }
    }
#endif
    if (!busy() && timer_ != nullptr) {
        timer_->stop();
    }
}

bool SettingsClient::flush(int timeoutMs)
{
    const QPointer<SettingsClient> alive(this);
    QElapsedTimer timer;
    timer.start();
    while (busy() && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        if (!alive) {
            return false;
        }
        QThread::msleep(1);
    }
    QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
    return alive && !alive->busy();
}

} // namespace vedit::workspace::settings
