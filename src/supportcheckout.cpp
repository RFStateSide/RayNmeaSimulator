/*
 * RayNmeaSimulator - NMEA2000/NMEA0183 Marine Simulator
 *
 * Copyright (C) 2026 RF StateSide LLC
 *
 * This file is part of RayNmeaSimulator.
 *
 * RayNmeaSimulator is free software: you can redistribute it
 * and/or modify it under the terms of the GNU Affero General
 * Public License as published by the Free Software Foundation,
 * either version 3 of the License, or (at your option) any
 * later version.
 *
 * RayNmeaSimulator is distributed in the hope that it will
 * be useful, but WITHOUT ANY WARRANTY; without even the
 * implied warranty of MERCHANTABILITY or FITNESS FOR A
 * PARTICULAR PURPOSE. See the GNU Affero General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Affero General
 * Public License along with RayNmeaSimulator.
 * If not, see <https://www.gnu.org/licenses/>.
 */

#include "supportcheckout.h"
#include "aboutlinks.h"
#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QDialogButtonBox>
#include <QEvent>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QWidget>
namespace {
constexpr qint64 maxBody = 64;

// Keep the modeless dialog tied to its Help or About window.
class SupportDialog final : public QDialog {
public:
    explicit SupportDialog(QWidget *origin) : QDialog(origin) {
        setObjectName("supportDialog");
        setWindowTitle(tr("Support RayNmeaSimulator"));
        setAttribute(Qt::WA_DeleteOnClose);
        origin->installEventFilter(this);
        auto *grid = new QGridLayout(this);
        grid->setContentsMargins(20, 18, 20, 16);
        grid->setHorizontalSpacing(24);
        grid->setVerticalSpacing(12);
        auto heading = [this](const QString &text) {
            auto *label = new QLabel(text, this);
            auto font = label->font();
            font.setBold(true);
            if (font.pointSizeF() > 0) font.setPointSizeF(font.pointSizeF() * 1.15);
            label->setFont(font);
            return label;
        };
        auto *logo = new QLabel(this);
        const bool dark = palette().color(QPalette::Window).lightness() < 128;
        const QPixmap brand(dark ? ":/resources/branding/RfssLogo1024_659_white.png"
                                 : ":/resources/branding/RfssLogo1024_659.png");
        logo->setPixmap(brand.scaled(96, 62, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        grid->addWidget(logo, 0, 0, Qt::AlignCenter);
        auto *summary = new QLabel(tr("RayNmeaSimulator is free to use. Voluntary contributions help fund "
                                      "development and maintenance. They do not unlock extra features."), this);
        summary->setWordWrap(true);
        summary->setMinimumWidth(fontMetrics().horizontalAdvance('M') * 24);
        grid->addWidget(summary, 0, 1);
        grid->addWidget(heading(tr("Use your phone")), 1, 0, Qt::AlignCenter);
        grid->addWidget(heading(tr("Use this computer")), 1, 1);

        auto *qr = new QLabel(this);
        qr->setObjectName("supportQr");
        qr->setAccessibleName(tr("Scan to support RayNmeaSimulator with PayPal"));
        // The bundled checkoutUrl() QR has four pixels per module and a four-module white border.
        qr->setPixmap(QPixmap(":/resources/branding/support-raynmeasimulator.png"));
        grid->addWidget(qr, 2, 0, Qt::AlignCenter);
        grid->addWidget(new QLabel(tr("Scan with your camera."), this), 3, 0, Qt::AlignCenter);

        auto *computer = new QVBoxLayout;
        computer->setSpacing(10);
        auto *intro = new QLabel(tr("PayPal processes your contribution."), this);
        intro->setWordWrap(true);
        computer->addWidget(intro);
        browser = new QPushButton(tr("Open Secure Checkout"), this);
        browser->setObjectName("supportBrowser");
        auto *copy = new QPushButton(tr("Copy Checkout Link"), this);
        copy->setObjectName("supportCopy");
        for (auto *button : {browser, copy}) {
            button->setAutoDefault(false);
            button->setMinimumHeight(34);
            computer->addWidget(button);
        }
        connect(copy, &QPushButton::clicked, this, [copy] {
            QApplication::clipboard()->setText(SupportCheckout::checkoutUrl().toString());
            copy->setText(tr("Link copied"));
            QTimer::singleShot(2000, copy, [copy] { copy->setText(tr("Copy Checkout Link")); });
        });
        computer->addStretch();
        grid->addLayout(computer, 2, 1);
        grid->addWidget(new QLabel(SupportCheckout::checkoutUrl().host(), this), 3, 1, Qt::AlignCenter);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        auto *footer = new QHBoxLayout;
        footer->addWidget(new QLabel(tr("Thank you for supporting RayNmeaSimulator!"), this));
        footer->addStretch();
        footer->addWidget(buttons);
        grid->addLayout(footer, 4, 0, 1, 2);
        grid->setColumnStretch(1, 1);
    }

    QPushButton *browser;

private:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (watched == parentWidget() && event->type() == QEvent::Hide) reject();
        return QDialog::eventFilter(watched, event);
    }
};
#ifdef RAYNMEA_TESTING
QPointer<SupportCheckout> testInstance;
#endif
}
QUrl SupportCheckout::availabilityUrl() { return QUrl("https://rfstateside.com/support/checkout/raynmeasimulator/availability"); }
QUrl SupportCheckout::checkoutUrl() { return QUrl("https://rfstateside.com/support/checkout/raynmeasimulator"); }
SupportCheckout::SupportCheckout(QObject *parent, QNetworkAccessManager *transport, int timeoutMs, Browser opener)
    : QObject(parent), network(transport ? transport : new QNetworkAccessManager(this)),
      timeout(timeoutMs), browser(opener ? std::move(opener) : Browser([](QWidget *parent, const QUrl &url) { AboutLinks::open(parent, url); })) {
    deadline.setSingleShot(true);
    connect(&deadline, &QTimer::timeout, this, [this] { finish(false); });
    connect(qApp, &QCoreApplication::aboutToQuit, this, &SupportCheckout::cancel);
}
SupportCheckout::~SupportCheckout() { cancel(); }
SupportCheckout *SupportCheckout::instance() {
#ifdef RAYNMEA_TESTING
    if (testInstance) return testInstance;
#endif
    static QPointer<SupportCheckout> shared;
    if (!shared) shared = new SupportCheckout(qApp);
    return shared;
}
#ifdef RAYNMEA_TESTING
void SupportCheckout::setTestInstance(SupportCheckout *controller) { testInstance = controller; }
#endif
void SupportCheckout::cancel() {
    deadline.stop();
    if (owner) owner->removeEventFilter(this);
    disconnect(ownerDestroyed);
    owner.clear();
    if (reply) {
        auto *p = reply.data(); reply.clear();
        p->disconnect(this); p->abort(); p->deleteLater();
    }
    body.clear();
}
bool SupportCheckout::eventFilter(QObject *watched, QEvent *event) {
    if (watched == owner && (event->type() == QEvent::Close || event->type() == QEvent::Hide)) cancel();
    return QObject::eventFilter(watched, event);
}
void SupportCheckout::showDialog(QWidget *origin) {
    if (!origin) return;
    auto *window = origin->window();
    for (auto *active : window->findChildren<QDialog *>("supportDialog", Qt::FindDirectChildrenOnly)) {
        if (active->isVisible()) {
            active->raise();
            active->activateWindow();
            return;
        }
    }
    auto *dialog = new SupportDialog(window);
    connect(dialog->browser, &QPushButton::clicked, this, [this, dialog] { start(dialog); });
    dialog->show();
}

void SupportCheckout::start(QWidget *origin) {
    // Coalesce overlap and double-clicks, including reentrancy during browser handoff.
    if (!origin || busy() || (handoff.isValid() && handoff.elapsed() < 1000)) return;
    owner = origin->window();
    owner->installEventFilter(this);
    ownerDestroyed = connect(owner, &QObject::destroyed, this, &SupportCheckout::cancel);
    body.clear();
    QNetworkRequest request(availabilityUrl());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::AuthenticationReuseAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    request.setRawHeader("Accept", "text/plain");
    request.setRawHeader("Accept-Encoding", "identity");
    request.setTransferTimeout(timeout);
    reply = network->get(request);
    reply->setReadBufferSize(maxBody + 1);
    auto *p = reply.data();
    connect(p, &QIODevice::readyRead, this, [this, p] {
        if (reply == p && !consume()) finish(false);
    });
    connect(p, &QNetworkReply::metaDataChanged, this, [this, p] {
        if (reply == p && p->header(QNetworkRequest::ContentLengthHeader).toLongLong() > maxBody) finish(false);
    });
    connect(p, &QNetworkReply::finished, this, [this, p] {
        if (reply != p) return;
        const bool bounded = consume();
        finish(bounded && p->error() == QNetworkReply::NoError
               && p->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200
               && !p->attribute(QNetworkRequest::RedirectionTargetAttribute).isValid()
               && body == "rfss-checkout-v1");
    });
    deadline.start(timeout);
}
bool SupportCheckout::consume() {
    // Read at most one byte beyond the cap, even if a backend ignores its read buffer.
    body += reply->read(maxBody + 1 - body.size());
    return body.size() <= maxBody && reply->bytesAvailable() == 0;
}
void SupportCheckout::finish(bool available) {
    if (!reply) return;
    QPointer<QWidget> parent = owner;
    handoff.start();
    cancel(); // Disconnect/abort before external code can reenter or destroy the origin.
    if (parent) browser(parent, available ? checkoutUrl() : QUrl(QString::fromLatin1(AboutLinks::SupportUrl)));
    // A failed browser handoff never launches a second checkout.
}
