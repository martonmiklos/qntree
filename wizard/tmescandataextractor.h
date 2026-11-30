#pragma once

#include "qregularexpression.h"

class TMEScanDataExtractor
{
public:
    static bool extractData(const QString &scanData, double &qty, QString &extractedPn)
    {
        static QRegularExpression bigQrRe("QTY:([0-9]*)\\sPN:([^\\s]*)\\s(.*)PO:([^\\s]*).*");
        auto matches = bigQrRe.match(scanData);
        if (matches.hasMatch()) {
            qty = matches.captured(1).toDouble();
            extractedPn = matches.captured(2);
            //m_poFromQr = matches.captured(3);
            return true;
        }
        return false;
    }
};
