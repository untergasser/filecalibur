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

#ifndef PATHORDER_H
#define PATHORDER_H

#include <QByteArray>
#include <QByteArrayList>
#include <QList>

// In the order people expect "a2" comes before "a10", case and accents do not matter, and "foto.jpg"
// comes before "foto (2).jpg". It does not use the rules of the system, so lists that were sorted on
// different computers can be compared line by line.
enum PathOrder {
    // The files in subdirectories come before the files directly in a directory, as in a file manager
    FoldersFirst,
    // The other way around. For equal files the first one stays, so here it is the one further up.
    FilesFirst
};

// Two paths are in the right order if their keys are, compared as bytes. Only paths of the same file
// with different slashes have the same key.
QByteArray sortKey(QByteArray path, PathOrder order);

// Sorts the numbers by their keys, which are at the same places
void sortByKey(QList<int> &numbers, const QByteArrayList &keys);

#endif // PATHORDER_H
