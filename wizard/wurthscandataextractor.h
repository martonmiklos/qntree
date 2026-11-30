#pragma once

#include "qregularexpression.h"

class WurthScanDataExtractor
{
public:
    static bool extractData(const QString &scannedData, double &qty, QString &extractedPn)
    {
        // Würth labels use 061P<part number>Q<quantity>1T<additional data>[)>].
        // The final [)>] is the barcode marker; the data after 1T is not needed here.
        static const QRegularExpression wurthBarcodePattern(QStringLiteral("^061P(.+?)Q([0-9]+)1T.*\\[\\)>\\]$"));
        const QRegularExpressionMatch wurthMatch = wurthBarcodePattern.match(scannedData);
        if (wurthMatch.hasMatch()) {
            extractedPn = wurthMatch.captured(1);
            qty = wurthMatch.captured(2).toDouble();
            return true;
        }
        return false;
    }
};
