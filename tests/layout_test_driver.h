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

#pragma once
#include "mainwindow.h"
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>

namespace TestDialogs {
inline bool chooseLayout(QDialog *dialog)
{
    auto *type = dialog->findChild<QComboBox *>("saveDocumentType");
    if (!type) return false;
    type->setCurrentIndex(0);
    dialog->accept();
    return true;
}

inline bool saveLayoutAs(MainWindow &window, const QString &name, bool overwrite = false)
{
    auto *action = window.findChild<QAction *>("actionSave");
    if (!action) return false;
    bool picked = false, named = false, unexpected = false;
    QTimer driver;
    QObject::connect(&driver, &QTimer::timeout, [&] {
        auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!dialog) return;
        if (!picked && chooseLayout(dialog)) {
            picked = true;
            return;
        }
        if (auto *input = qobject_cast<QInputDialog *>(dialog); picked && input) {
            input->setTextValue(name);
            named = true;
            input->accept();
            return;
        }
        if (auto *box = qobject_cast<QMessageBox *>(dialog);
            named && box && box->windowTitle() == "Layout Exists") {
            if (auto *button = box->button(overwrite ? QMessageBox::Yes : QMessageBox::No)) {
                button->click();
                return;
            }
        }
        unexpected = true;
        dialog->reject();
    });
    driver.start(5);
    action->trigger();
    return picked && named && !unexpected;
}

inline bool closeDiscardingLayout(MainWindow &window)
{
    QTimer driver;
    QObject::connect(&driver, &QTimer::timeout, [&] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (box && box->parentWidget() == &window && box->objectName() == "layoutCloseDialog")
            if (auto *discard = box->button(QMessageBox::Discard)) discard->click();
    });
    driver.start(5);
    return window.close();
}
}
