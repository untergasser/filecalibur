/****************************************************************************
**
**  (c) Copyright 2014 by Dr. Andreas Untergasser
**      All rights reserved.
**
**  This file is part of Filecalibur.
**
**  Filecalibur is free software: you can redistribute it and/or modify
**  it under the terms of the GNU General Public License as published by
**  the Free Software Foundation, either version 3 of the License, or
**  (at your option) any later version.
**
**  Filecalibur is distributed in the hope that it will be useful,
**  but WITHOUT ANY WARRANTY; without even the implied warranty of
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**  GNU General Public License for more details.
**
**  You should have received a copy of the GNU General Public License
**  along with Filecalibur.  If not, see <http://www.gnu.org/licenses/>.
**
****************************************************************************/

#include "pathorder.h"
#include "collection.h"

#include <QPair>
#include <QString>

#include <algorithm>
#include <cstring>

// The bytes of a key: The end of a name is the smallest, so a short name comes before a longer one that
// starts with it. Then come signs, numbers and letters. The letters a to z stand for themselves, all
// others have larger bytes in UTF-8.
static const char endOfOriginal = 0;
static const char endOfName = 1;
static const char firstPlace = 2;
static const char secondPlace = 3;
static const char firstSign = 4;
static const char otherSign = 0x2e;
static const char numberStart = 0x2f;

// The dot is first, then "foto.tar.gz" comes before "foto (2).tar.gz"
static const char signOrder[] = ". !\"#$%&'()*+,-:;<=>?@[\\]^_`{|}~";

static void appendNumber(QByteArray &key, QByteArray digits)
{
    int zeros = 0;
    while ((zeros < digits.size()) and (digits.at(zeros) == '0')) {
        zeros++;
    }
    digits.remove(0, zeros);
    // With more digits the number is larger
    int length = static_cast<int>(digits.size());
    key.append(numberStart);
    key.append(static_cast<char>((length >> 8) & 0xff));
    key.append(static_cast<char>(length & 0xff));
    key.append(digits);
}

static void appendLetter(QByteArray &key, char32_t letter)
{
    if ((letter >= 'a') and (letter <= 'z')) {
        key.append(static_cast<char>(letter));
        return;
    }
    if ((letter > 0) and (letter < 0x80)) {
        const char *place = std::strchr(signOrder, static_cast<char>(letter));
        if (place != nullptr) {
            key.append(static_cast<char>(firstSign + (place - signOrder)));
            return;
        }
    }
    if ((QChar::isLetter(letter) == false) and (QChar::isMark(letter) == false)) {
        key.append(otherSign);
    }
    key.append(QString::fromUcs4(&letter, 1).toUtf8());
}

// The letters in lower case and without their accents
static QList<char32_t> plainLetters(const QByteArray &name)
{
    QList<char32_t> letters;
    letters.reserve(name.size());
    bool isAscii = true;
    for (char letter : name) {
        if (static_cast<unsigned char>(letter) >= 0x80) {
            isAscii = false;
        }
    }
    if (isAscii == true) {
        // This is the usual case and much faster
        const QByteArray lower = name.toLower();
        for (char letter : lower) {
            letters << static_cast<char32_t>(letter);
        }
        return letters;
    }
    QString text = collectionText(name).normalized(QString::NormalizationForm_KD).toCaseFolded();
    // The German sharp s
    text.replace(QChar(0x00df), "ss");
    const QList<uint> all = text.toUcs4();
    for (uint letter : all) {
        bool isAccent = (letter >= 0x0300) and (letter <= 0x036f);
        if (isAccent == false) {
            letters << static_cast<char32_t>(letter);
        }
    }
    return letters;
}

static void appendName(QByteArray &key, const QByteArray &name)
{
    QByteArray digits;
    const QList<char32_t> letters = plainLetters(name);
    for (char32_t letter : letters) {
        if ((letter >= '0') and (letter <= '9')) {
            digits.append(static_cast<char>(letter));
            continue;
        }
        if (digits.isEmpty() == false) {
            appendNumber(key, digits);
            digits.clear();
        }
        appendLetter(key, letter);
    }
    if (digits.isEmpty() == false) {
        appendNumber(key, digits);
    }
    key.append(endOfName);
}

QByteArray sortKey(QByteArray path, PathOrder order)
{
    char folderPlace = firstPlace;
    char filePlace = secondPlace;
    if (order == FilesFirst) {
        folderPlace = secondPlace;
        filePlace = firstPlace;
    }
    // Together with slashes a backslash is part of a name on Linux
    bool isBackslashUsed = (isWindowsPath(path) == true) or (path.contains('/') == false);

    // Behind each name follows the original. It decides if there is no other difference, and it keeps the
    // files of two directories apart that only differ in case.
    QByteArray key;
    key.reserve(2 * path.size() + 64);
    int start = 0;
    for (int i = 0; i < path.size(); i++) {
        char letter = path.at(i);
        if ((letter == '/') or ((letter == '\\') and (isBackslashUsed == true))) {
            QByteArray folder = path.mid(start, i - start);
            key.append(folderPlace);
            appendName(key, folder);
            key.append(folder);
            key.append(endOfOriginal);
            start = i + 1;
        }
    }

    // The extension is compared last, then "foto.jpg" comes before "foto.alt.jpg"
    QByteArray file = path.mid(start);
    QByteArray name = file;
    QByteArray extension;
    int dot = static_cast<int>(file.lastIndexOf('.'));
    if (dot > 0) {
        name = file.left(dot);
        extension = file.mid(dot + 1);
    }
    key.append(filePlace);
    appendName(key, name);
    appendName(key, extension);
    key.append(file);
    return key;
}

void sortByKey(QList<int> &numbers, const QByteArrayList &keys)
{
    QList<QPair<QByteArray, int>> keyed;
    keyed.reserve(numbers.size());
    for (int i = 0; i < numbers.size(); i++) {
        keyed << qMakePair(keys.at(i), numbers.at(i));
    }
    std::sort(keyed.begin(), keyed.end());
    for (int i = 0; i < numbers.size(); i++) {
        numbers[i] = keyed.at(i).second;
    }
}
