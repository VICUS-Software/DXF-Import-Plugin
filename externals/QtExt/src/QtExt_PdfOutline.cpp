/*	QtExt - Qt-based utility classes and functions (extends Qt library)

	Copyright (c) 2014-today, Institut für Bauklimatik, TU Dresden, Germany

	Primary authors:
	  Heiko Fechner    <heiko.fechner -[at]- tu-dresden.de>
	  Andreas Nicolai

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.  If not, see <http://www.gnu.org/licenses/>.

	Dieses Programm ist Freie Software: Sie können es unter den Bedingungen
	der GNU General Public License, wie von der Free Software Foundation,
	Version 3 der Lizenz oder (nach Ihrer Wahl) jeder neueren
	veröffentlichten Version, weiter verteilen und/oder modifizieren.

	Dieses Programm wird in der Hoffnung bereitgestellt, dass es nützlich sein wird, jedoch
	OHNE JEDE GEWÄHR,; sogar ohne die implizite
	Gewähr der MARKTFÄHIGKEIT oder EIGNUNG FÜR EINEN BESTIMMTEN ZWECK.
	Siehe die GNU General Public License für weitere Einzelheiten.

	Sie sollten eine Kopie der GNU General Public License zusammen mit diesem
	Programm erhalten haben. Wenn nicht, siehe <https://www.gnu.org/licenses/>.
*/

#include "QtExt_PdfOutline.h"

#include <algorithm>
#include <iterator>
#include <map>

#include <QFile>
#include <QRegularExpression>
#include <QStringList>

namespace QtExt {

namespace {

/*! Text string as UTF-16BE with byte order mark, written as hex string - safe for every character. */
QByteArray pdfText(const QString & text) {
	QByteArray hex = "<FEFF";
	for (QChar c : text)
		hex += QByteArray::number(c.unicode() + 0x10000, 16).right(4).toUpper();
	return hex + ">";
}


/*! Body of the dictionary of object \a number in its last definition, without the outer brackets; empty when the
	object is not found or is no dictionary. */
QByteArray objectDictionary(const QByteArray & data, unsigned int number) {
	const QByteArray head = QByteArray::number(number) + " 0 obj";
	qsizetype pos = -1;
	qsizetype from = data.size();
	// the last definition counts, and the number must not be the tail of a longer one
	while (from > 0) {
		const qsizetype p = data.lastIndexOf(head, from - 1);
		if (p < 0)
			break;
		if (p == 0 || data[p - 1] == '\n' || data[p - 1] == '\r' || data[p - 1] == ' ') {
			pos = p;
			break;
		}
		from = p;
	}
	if (pos < 0)
		return QByteArray();
	const qsizetype open = data.indexOf("<<", pos + head.size());
	const qsizetype end = data.indexOf("endobj", pos + head.size());
	if (open < 0 || end < 0 || open > end)
		return QByteArray();
	// matching closing brackets, nested dictionaries included
	int depth = 0;
	for (qsizetype i = open; i < end - 1; ++i) {
		if (data[i] == '<' && data[i + 1] == '<') {
			++depth;
			++i;
		}
		else if (data[i] == '>' && data[i + 1] == '>') {
			--depth;
			if (depth == 0)
				return data.mid(open + 2, i - open - 2);
			++i;
		}
	}
	return QByteArray();
}


/*! Object number of the reference stored under \a key, 0 when there is none. */
unsigned int reference(const QByteArray & dictionary, const char * key) {
	QRegularExpression re(QString("%1\\s+(\\d+)\\s+0\\s+R").arg(QRegularExpression::escape(key)));
	QRegularExpressionMatch m = re.match(QString::fromLatin1(dictionary));
	return m.hasMatch() ? m.captured(1).toUInt() : 0;
}


/*! Collects the page objects of the page tree below \a node in document order. */
bool collectPages(const QByteArray & data, unsigned int node, std::vector<unsigned int> & pages, int depth = 0) {
	if (depth > 32)
		return false;		// a cycle - no sane document nests that deep
	const QByteArray dict = objectDictionary(data, node);
	if (dict.isEmpty())
		return false;
	if (!QString::fromLatin1(dict).contains(QRegularExpression("/Type\\s*/Pages\\b"))) {
		pages.push_back(node);
		return true;
	}
	QRegularExpressionMatch kids = QRegularExpression("/Kids\\s*\\[([^\\]]*)\\]").match(QString::fromLatin1(dict));
	if (!kids.hasMatch())
		return false;
	QRegularExpressionMatchIterator it = QRegularExpression("(\\d+)\\s+0\\s+R").globalMatch(kids.captured(1));
	while (it.hasNext())
		if (!collectPages(data, it.next().captured(1).toUInt(), pages, depth + 1))
			return false;
	return true;
}


/*! Removes the entry \a key with a simple value (a name or a reference) from a dictionary body. */
QByteArray removeEntry(QByteArray dictionary, const char * key) {
	QString text = QString::fromLatin1(dictionary);
	text.remove(QRegularExpression(QString("%1\\s+(\\d+\\s+0\\s+R|/\\w+|\\([^)]*\\))").arg(QRegularExpression::escape(key))));
	return text.toLatin1();
}

} // anonymous namespace


bool addPdfOutline(const QString & fileName, const std::vector<PdfOutlineEntry> & entries,
				   const PdfDocumentInfo & info, QString * errorMessage)
{
	auto fail = [errorMessage](const QString & message) {
		if (errorMessage != nullptr)
			*errorMessage = message;
		return false;
	};

	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly))
		return fail(QString("Cannot read '%1'.").arg(fileName));
	const QByteArray data = file.readAll();
	file.close();

	// *** the trailer of the last revision ***
	const qsizetype startxref = data.lastIndexOf("startxref");
	const qsizetype trailerPos = data.lastIndexOf("trailer");
	if (startxref < 0 || trailerPos < 0 || trailerPos > startxref)
		return fail("No classic cross reference table.");
	const QString trailer = QString::fromLatin1(data.mid(trailerPos, startxref - trailerPos));
	const QRegularExpressionMatch prevMatch = QRegularExpression("startxref\\s+(\\d+)")
			.match(QString::fromLatin1(data.mid(startxref, 64)));
	const QRegularExpressionMatch sizeMatch = QRegularExpression("/Size\\s+(\\d+)").match(trailer);
	const unsigned int root = reference(trailer.toLatin1(), "/Root");
	const unsigned int infoObject = reference(trailer.toLatin1(), "/Info");
	if (!prevMatch.hasMatch() || !sizeMatch.hasMatch() || root == 0)
		return fail("Incomplete trailer.");
	const QRegularExpressionMatch idMatch = QRegularExpression("/ID\\s*\\[[^\\]]*\\]").match(trailer);

	// *** catalog and pages ***
	const QByteArray catalog = objectDictionary(data, root);
	const unsigned int pageTree = reference(catalog, "/Pages");
	std::vector<unsigned int> pages;
	if (catalog.isEmpty() || pageTree == 0 || !collectPages(data, pageTree, pages) || pages.empty())
		return fail("Page tree not readable.");

	// *** bookmark tree: parent of every entry, as indexes; -1 is the outline root ***
	std::vector<int> parent(entries.size(), -1);
	std::vector<unsigned int> level(entries.size(), 1);
	for (unsigned int i = 0; i < entries.size(); ++i) {
		int p = (int)i - 1;
		while (p >= 0 && level[(unsigned int)p] >= entries[i].m_level)
			p = parent[(unsigned int)p];
		parent[i] = p;
		level[i] = (p < 0) ? 1 : level[(unsigned int)p] + 1;
	}
	std::map<int, std::vector<unsigned int> > children;		// -1 for the root
	for (unsigned int i = 0; i < entries.size(); ++i)
		children[parent[i]].push_back(i);
	// all bookmarks open: the count of an entry is the number of all entries below it
	std::vector<unsigned int> descendants(entries.size(), 0);
	for (int i = (int)entries.size() - 1; i >= 0; --i)
		if (parent[(unsigned int)i] >= 0)
			descendants[(unsigned int)parent[(unsigned int)i]] += descendants[(unsigned int)i] + 1;

	// *** the new objects ***
	unsigned int nextNumber = sizeMatch.captured(1).toUInt();
	const unsigned int outlineRoot = entries.empty() ? 0 : nextNumber++;
	std::vector<unsigned int> numbers(entries.size());
	for (unsigned int & n : numbers)
		n = nextNumber++;
	const unsigned int newInfo = (infoObject != 0) ? infoObject : nextNumber++;

	std::map<unsigned int, QByteArray> objects;
	auto ref = [](unsigned int n) { return QByteArray::number(n) + " 0 R"; };

	if (!entries.empty()) {
		const std::vector<unsigned int> & top = children[-1];
		objects[outlineRoot] = "<< /Type /Outlines /First " + ref(numbers[top.front()]) + " /Last " +
							   ref(numbers[top.back()]) + " /Count " + QByteArray::number((int)entries.size()) + " >>";
		for (unsigned int i = 0; i < entries.size(); ++i) {
			const std::vector<unsigned int> & siblings = children[parent[i]];
			const std::size_t pos = std::find(siblings.begin(), siblings.end(), i) - siblings.begin();
			const unsigned int page = std::min<unsigned int>(std::max(1u, entries[i].m_page), (unsigned int)pages.size());
			QByteArray obj = "<< /Title " + pdfText(entries[i].m_title) +
							 " /Parent " + ref(parent[i] < 0 ? outlineRoot : numbers[(unsigned int)parent[i]]) +
							 " /Dest [" + ref(pages[page - 1]) + " /Fit]";
			if (pos > 0)
				obj += " /Prev " + ref(numbers[siblings[pos - 1]]);
			if (pos + 1 < siblings.size())
				obj += " /Next " + ref(numbers[siblings[pos + 1]]);
			std::map<int, std::vector<unsigned int> >::const_iterator kids = children.find((int)i);
			if (kids != children.end() && !kids->second.empty())
				obj += " /First " + ref(numbers[kids->second.front()]) + " /Last " + ref(numbers[kids->second.back()]) +
					   " /Count " + QByteArray::number(descendants[i]);
			objects[numbers[i]] = obj + " >>";
		}
	}

	// the catalog again, with the bookmarks and the bookmark panel opened; the XMP metadata of Qt carries an empty
	// title and author and would win over the information dictionary in most readers, so it is dropped
	QByteArray newCatalog = removeEntry(removeEntry(removeEntry(catalog, "/Outlines"), "/PageMode"), "/Metadata");
	if (!entries.empty())
		newCatalog += "\n/Outlines " + ref(outlineRoot) + "\n/PageMode /UseOutlines\n";
	objects[root] = "<<" + newCatalog + ">>";

	// the information dictionary, the entries of Qt kept where nothing new is given
	QByteArray infoDict = (infoObject != 0) ? objectDictionary(data, infoObject) : QByteArray();
	auto setInfo = [&infoDict](const char * key, const QString & value) {
		if (value.isEmpty())
			return;
		QString text = QString::fromLatin1(infoDict);
		text.remove(QRegularExpression(QString("%1\\s*(\\((?:[^()\\\\]|\\\\.)*\\)|<[0-9A-Fa-f]*>)")
									   .arg(QRegularExpression::escape(key))));
		infoDict = text.toLatin1() + "\n" + key + " " + pdfText(value);
	};
	setInfo("/Title", info.m_title);
	setInfo("/Author", info.m_author);
	setInfo("/Subject", info.m_subject);
	setInfo("/Creator", info.m_creator);
	objects[newInfo] = "<<" + infoDict + "\n>>";

	// *** append: objects, cross reference sections, trailer ***
	QByteArray update = "\n";
	std::map<unsigned int, qsizetype> offsets;
	for (const std::pair<const unsigned int, QByteArray> & o : objects) {
		offsets[o.first] = data.size() + update.size();
		update += QByteArray::number(o.first) + " 0 obj\n" + o.second + "\nendobj\n";
	}
	const qsizetype xrefOffset = data.size() + update.size();
	update += "xref\n";
	// one subsection per run of consecutive numbers
	std::map<unsigned int, qsizetype>::const_iterator it = offsets.begin();
	while (it != offsets.end()) {
		std::map<unsigned int, qsizetype>::const_iterator runEnd = it;
		unsigned int count = 1;
		while (std::next(runEnd) != offsets.end() && std::next(runEnd)->first == runEnd->first + 1) {
			++runEnd;
			++count;
		}
		update += QByteArray::number(it->first) + " " + QByteArray::number(count) + "\n";
		for (unsigned int k = 0; k < count; ++k, ++it)
			update += QByteArray::number(it->second).rightJustified(10, '0') + " 00000 n \n";
	}
	const unsigned int newSize = std::max(nextNumber, sizeMatch.captured(1).toUInt());
	update += "trailer\n<< /Size " + QByteArray::number(newSize) + " /Root " + ref(root) + " /Info " + ref(newInfo) +
			  " /Prev " + prevMatch.captured(1).toLatin1();
	if (idMatch.hasMatch())
		update += " " + idMatch.captured(0).toLatin1();
	update += " >>\nstartxref\n" + QByteArray::number(xrefOffset) + "\n%%EOF\n";

	if (!file.open(QIODevice::Append))
		return fail(QString("Cannot write '%1'.").arg(fileName));
	const bool written = file.write(update) == update.size();
	file.close();
	if (!written)
		return fail(QString("Cannot write '%1'.").arg(fileName));
	return true;
}

} // namespace QtExt
