#include "invoice.h"
#include <QBuffer>
#include <QPdfWriter>
#include <QSaveFile>
#include <QTextDocument>
#include <QAbstractTextDocumentLayout>
#include <QPainter>
#include <QPageSize>
#include <cmath>

QString Invoice::escape(const QString &text) {
    // Permit wrapping even for long references without spaces; never interpret input as HTML.
    QString wrapped;
    int run=0;
    for (QChar ch:text) {
        wrapped+=QString(ch).toHtmlEscaped();
        if (ch.isSpace()) run=0;
        else if (++run==28) { wrapped+="&#8203;"; run=0; }
    }
    wrapped.replace('\n',"<br/>");
    return wrapped;
}

bool Invoice::writeDocument(const QString &path, const QString &html, const QString &title, QString *error) {
    if (error) error->clear();
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) { if(error) *error=file.errorString(); return false; }
    bool rendered=true;
    {
        QPdfWriter writer(&file); writer.setResolution(96); writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageMargins(QMarginsF(16,15,16,17)); writer.setTitle(title); writer.setCreator("ANIWORLD");
        QTextDocument document; document.setDefaultFont(QFont("Segoe UI",11));
        document.documentLayout()->setPaintDevice(&writer);
        const int footer=30;
        document.setPageSize(QSizeF(writer.width(),writer.height()-footer)); document.setHtml(html);
        QPainter painter;
        if (!painter.begin(&writer)) { if(error) *error="Impossible de créer le document PDF."; return false; }
        const int pages=document.pageCount(); const qreal contentHeight=document.pageSize().height();
        for(int page=0;page<pages;++page) {
            if(page && !writer.newPage()) { rendered=false; break; }
            painter.save(); painter.setClipRect(QRectF(0,0,writer.width(),contentHeight));
            painter.translate(0,-page*contentHeight);
            document.drawContents(&painter,QRectF(0,page*contentHeight,writer.width(),contentHeight)); painter.restore();
            painter.setPen(QColor("#7c929a")); painter.setFont(QFont("Segoe UI",8));
            painter.drawText(QRectF(0,writer.height()-20,writer.width(),20),Qt::AlignRight,QString("ANIWORLD  |  %1 / %2").arg(page+1).arg(pages));
        }
        rendered=painter.end() && rendered;
    }
    if(!rendered) { if(error) *error="Impossible de terminer le document PDF."; return false; }
    if(!file.commit()) { if(error) *error=file.errorString(); return false; }
    return true;
}

