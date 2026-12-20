# -------------------------
# Project for QtExt library
# -------------------------

TARGET = QtExt
TEMPLATE = lib

# this pri must be sourced from all our libraries,
# it contains all functions defined for casual libraries
include( ../IBK/IBK.pri )

QT += gui core network widgets printsupport svg

win32 {
	# On Windows, we want a Dll
	#DEFINES += QtExt_DLL
	#DEFINES += QtExt_MAKEDLL
	#CONFIG += shared
}

unix|mac {
	VER_MAJ = 2
	VER_MIN = 0
	VER_PAT = 0
	VERSION = $${VER_MAJ}.$${VER_MIN}.$${VER_PAT}
}

LIBS += -lIBK

INCLUDEPATH += src/ \
		../IBK/src

DEPENDPATH = $${INCLUDEPATH}


HEADERS += \
	src/QtExt_ActiveLabel.h \
	src/QtExt_AsciiDocReportWriter.h \
	src/QtExt_AspectRatioBitmapLabel.h \
	src/QtExt_AutoUpdateDialog.h \
	src/QtExt_AutoUpdater.h \
	src/QtExt_BrowseFilenameWidget.h \
	src/QtExt_CellSizeFormater.h \
	src/QtExt_ChartScene.h \
	src/QtExt_ClickableLabel.h \
	src/QtExt_ColorButton.h \
	src/QtExt_ColorEditWidget.h \
	src/QtExt_ColorListModel.h \
	src/QtExt_ComboBoxCountries.h \
	src/QtExt_ComboBoxFontSize.h \
	src/QtExt_Constants.h \
	src/QtExt_ConstructionGraphicsSceneBase.h \
	src/QtExt_ConstructionGraphicsSceneHorizontal.h \
	src/QtExt_ConstructionGraphicsSceneVertical.h \
	src/QtExt_ConstructionLayer.h \
	src/QtExt_ConstructionView.h \
	src/QtExt_ConstructionViewHoverToSelect.h \
	src/QtExt_ConstructionViewWidget.h \
	src/QtExt_Conversions.h \
	src/QtExt_CoordinateIndexEdit.h \
	src/QtExt_DatabaseReference.h \
	src/QtExt_DateTimeInputDialog.h \
	src/QtExt_Directories.h \
	src/QtExt_DoubleWidgetBase.h \
	src/QtExt_ExpandableWidget.h \
	src/QtExt_FeatureWidget.h \
	src/QtExt_FileSelectionWidget.h \
	src/QtExt_FlexLayout.h \
	src/QtExt_FileTreeSelector.h \
	src/QtExt_FilterComboBox.h \
	src/QtExt_FooterFrame.h \
	src/QtExt_GraphicsRectItemWithHatch.h \
	src/QtExt_GraphicsTextItemInRect.h \
	src/QtExt_HeaderFrame.h \
	src/QtExt_HtmlReportWriter.h \
	src/QtExt_IconButton.h \
	src/QtExt_MsgBox.h \
	src/QtExt_OdtReportWriter.h \
	src/QtExt_ReportDocumentWriter.h \
	src/QtExt_SegmentedControl.h \
	src/QtExt_SegmentedPages.h \
	src/QtExt_SemanticReport.h \
	src/QtExt_HeadingLabel.h \
	src/QtExt_SmartLabel.h \
	src/QtExt_LanguageHandler.h \
	src/QtExt_LanguageStringEditWidget1.h \
	src/QtExt_LanguageStringEditWidget3.h \
	src/QtExt_LineProperties.h \
	src/QtExt_Locale.h \
	src/QtExt_Logger.h \
	src/QtExt_MaterialBase.h \
	src/QtExt_MaterialCategory.h \
	src/QtExt_MaterialDBItemDelegate.h \
	src/QtExt_MaterialDatabaseSelectionWidget.h \
	src/QtExt_MaterialTableModel.h \
	src/QtExt_MaterialTableProxyModel.h \
	src/QtExt_MergedCells.h \
	src/QtExt_NorthPanel.h \
	src/QtExt_PainterSaver.h \
	src/QtExt_PanelBase.h \
	src/QtExt_PanelButton.h \
	src/QtExt_ParameterEdit.h \
	src/QtExt_PushButton.h \
	src/QtExt_RectHatchingFunctions.h \
	src/QtExt_PdfOutline.h \
	src/QtExt_Report.h \
	src/QtExt_ReportFrameBase.h \
	src/QtExt_ReportFrameBlocks.h \
	src/QtExt_ReportFrameItemBand.h \
	src/QtExt_ReportFrameItemCover.h \
	src/QtExt_ReportFrameItemFigure.h \
	src/QtExt_ReportFrameItemBase.h \
	src/QtExt_ReportFrameItemConstructionView.h \
	src/QtExt_ReportFrameItemImage.h \
	src/QtExt_ReportFrameItemTable.h \
	src/QtExt_ReportFrameItemTextFrame.h \
	src/QtExt_ReportFrameLongTable.h \
	src/QtExt_ReportFrameTablePart.h \
	src/QtExt_ReportPreview.h \
	src/QtExt_ReportPreviewPageWidget.h \
	src/QtExt_ReportSettingsBase.h \
	src/QtExt_ReportStyle.h \
	src/QtExt_ReportTableOfContents.h \
	src/QtExt_ReportTitlePage.h \
	src/QtExt_ReportTableSpec.h \
	src/QtExt_ReportCheckIcon.h \
	src/QtExt_ReportFrameFlow.h \
	src/QtExt_ReportGraphics.h \
	src/QtExt_ReportUtilities.h \
	src/QtExt_RichTextEditWidget.h \
	src/QtExt_Settings.h \
	src/QtExt_Sleeper.h \
	src/QtExt_SplitWidget.h \
	src/QtExt_Splitter.h \
	src/QtExt_StackedWidgetResizable.h \
	src/QtExt_Style.h \
	src/QtExt_Table.h \
	src/QtExt_TableCell.h \
	src/QtExt_TableCellIcon.h \
	src/QtExt_TableWidget.h \
	src/QtExt_TextEditorExtended.h \
	src/QtExt_TextFrame.h \
	src/QtExt_TextFrameInformations.h \
	src/QtExt_TextFrameWidgetBase.h \
	src/QtExt_TextProperties.h \
	src/QtExt_ThumbnailHoverToSelect.h \
	src/QtExt_ToolBox.h \
	src/QtExt_TooltipCheckBox.h \
	src/QtExt_TooltipEventFilter.h \
	src/QtExt_TooltipLabel.h \
	src/QtExt_TooltipPopup.h \
	src/QtExt_TooltipPopupController.h \
	src/QtExt_TooltipRadioButton.h \
	src/QtExt_TreeWidget.h \
	src/QtExt_ValidatingInputBase.h \
	src/QtExt_ValidatingLineEdit.h \
	src/QtExt_ValidatingLineEditUnit.h \
	src/QtExt_ValidatingLineEditUnitManager.h \
	src/QtExt_ValueInputComboBox.h \
	src/QtExt_ViewBase.h \
	src/QtExt_WorkerThread.h \
	src/QtExt_WorkerThreadCommandLineTool.h \
	src/QtExt_WorkerThreadProgressDialog.h \
	src/QtExt_global.h \
	src/QtExt_headers.h \
	src/QtExt_varianthelper.h

SOURCES += \
	src/QtExt_ActiveLabel.cpp \
	src/QtExt_AsciiDocReportWriter.cpp \
	src/QtExt_AspectRatioBitmapLabel.cpp \
	src/QtExt_AutoUpdateDialog.cpp \
	src/QtExt_AutoUpdater.cpp \
	src/QtExt_BrowseFilenameWidget.cpp \
	src/QtExt_ChartScene.cpp \
	src/QtExt_ClickableLabel.cpp \
	src/QtExt_ColorButton.cpp \
	src/QtExt_ColorEditWidget.cpp \
	src/QtExt_ColorListModel.cpp \
	src/QtExt_ComboBoxCountries.cpp \
	src/QtExt_ComboBoxFontSize.cpp \
	src/QtExt_Constants.cpp \
	src/QtExt_ConstructionGraphicsSceneBase.cpp \
	src/QtExt_ConstructionGraphicsSceneHorizontal.cpp \
	src/QtExt_ConstructionGraphicsSceneVertical.cpp \
	src/QtExt_ConstructionLayer.cpp \
	src/QtExt_ConstructionView.cpp \
	src/QtExt_ConstructionViewHoverToSelect.cpp \
	src/QtExt_ConstructionViewWidget.cpp \
	src/QtExt_Conversions.cpp \
	src/QtExt_CoordinateIndexEdit.cpp \
	src/QtExt_DatabaseReference.cpp \
	src/QtExt_DateTimeInputDialog.cpp \
	src/QtExt_Directories.cpp \
	src/QtExt_DoubleWidgetBase.cpp \
	src/QtExt_ExpandableWidget.cpp \
	src/QtExt_FeatureWidget.cpp \
	src/QtExt_FileSelectionWidget.cpp \
	src/QtExt_FlexLayout.cpp \
	src/QtExt_FileTreeSelector.cpp \
	src/QtExt_FilterComboBox.cpp \
	src/QtExt_FooterFrame.cpp \
	src/QtExt_GraphicsRectItemWithHatch.cpp \
	src/QtExt_GraphicsTextItemInRect.cpp \
	src/QtExt_HeaderFrame.cpp \
	src/QtExt_HtmlReportWriter.cpp \
	src/QtExt_IconButton.cpp \
	src/QtExt_MsgBox.cpp \
	src/QtExt_OdtReportWriter.cpp \
	src/QtExt_SegmentedControl.cpp \
	src/QtExt_SegmentedPages.cpp \
	src/QtExt_HeadingLabel.cpp \
	src/QtExt_SmartLabel.cpp \
	src/QtExt_LanguageHandler.cpp \
	src/QtExt_LanguageStringEditWidget1.cpp \
	src/QtExt_LanguageStringEditWidget3.cpp \
	src/QtExt_Locale.cpp \
	src/QtExt_MaterialCategory.cpp \
	src/QtExt_MaterialDBItemDelegate.cpp \
	src/QtExt_MaterialDatabaseSelectionWidget.cpp \
	src/QtExt_MaterialTableModel.cpp \
	src/QtExt_MaterialTableProxyModel.cpp \
	src/QtExt_NorthPanel.cpp \
	src/QtExt_PainterSaver.cpp \
	src/QtExt_PanelBase.cpp \
	src/QtExt_PanelButton.cpp \
	src/QtExt_ParameterEdit.cpp \
	src/QtExt_PushButton.cpp \
	src/QtExt_RectHatchingFunctions.cpp \
	src/QtExt_PdfOutline.cpp \
	src/QtExt_Report.cpp \
	src/QtExt_ReportFrameBase.cpp \
	src/QtExt_ReportFrameBlocks.cpp \
	src/QtExt_ReportFrameItemBand.cpp \
	src/QtExt_ReportFrameItemCover.cpp \
	src/QtExt_ReportFrameItemFigure.cpp \
	src/QtExt_ReportFrameItemBase.cpp \
	src/QtExt_ReportFrameItemConstructionView.cpp \
	src/QtExt_ReportFrameItemImage.cpp \
	src/QtExt_ReportFrameItemTable.cpp \
	src/QtExt_ReportFrameItemTextFrame.cpp \
	src/QtExt_ReportFrameLongTable.cpp \
	src/QtExt_ReportFrameTablePart.cpp \
	src/QtExt_ReportPreview.cpp \
	src/QtExt_ReportPreviewPageWidget.cpp \
	src/QtExt_ReportSettingsBase.cpp \
	src/QtExt_ReportStyle.cpp \
	src/QtExt_ReportTableOfContents.cpp \
	src/QtExt_ReportTitlePage.cpp \
	src/QtExt_ReportTableSpec.cpp \
	src/QtExt_ReportCheckIcon.cpp \
	src/QtExt_ReportFrameFlow.cpp \
	src/QtExt_ReportGraphics.cpp \
	src/QtExt_ReportUtilities.cpp \
	src/QtExt_RichTextEditWidget.cpp \
	src/QtExt_Settings.cpp \
	src/QtExt_SplitWidget.cpp \
	src/QtExt_Splitter.cpp \
	src/QtExt_StackedWidgetResizable.cpp \
	src/QtExt_Style.cpp \
	src/QtExt_Table.cpp \
	src/QtExt_TableCell.cpp \
	src/QtExt_TableCellIcon.cpp \
	src/QtExt_TableWidget.cpp \
	src/QtExt_TextEditorExtended.cpp \
	src/QtExt_TextFrame.cpp \
	src/QtExt_TextFrameInformations.cpp \
	src/QtExt_TextFrameWidgetBase.cpp \
	src/QtExt_TextProperties.cpp \
	src/QtExt_ThumbnailHoverToSelect.cpp \
	src/QtExt_ToolBox.cpp \
	src/QtExt_TooltipCheckBox.cpp \
	src/QtExt_TooltipEventFilter.cpp \
	src/QtExt_TooltipLabel.cpp \
	src/QtExt_TooltipPopupController.cpp \
	src/QtExt_TooltipRadioButton.cpp \
	src/QtExt_TreeWidget.cpp \
	src/QtExt_ValidatingInputBase.cpp \
	src/QtExt_ValidatingLineEdit.cpp \
	src/QtExt_ValidatingLineEditUnit.cpp \
	src/QtExt_ValidatingLineEditUnitManager.cpp \
	src/QtExt_ValueInputComboBox.cpp \
	src/QtExt_ViewBase.cpp \
	src/QtExt_WorkerThread.cpp \
	src/QtExt_WorkerThreadCommandLineTool.cpp \
	src/QtExt_WorkerThreadProgressDialog.cpp

FORMS += \
	src/QtExt_AutoUpdateDialog.ui \
	src/QtExt_ConstructionViewWidget.ui \
	src/QtExt_CoordinateIndexEdit.ui \
	src/QtExt_DateTimeInputDialog.ui \
	src/QtExt_FileSelectionWidget.ui \
	src/QtExt_LanguageStringEditWidget1.ui \
	src/QtExt_LanguageStringEditWidget3.ui \
	src/QtExt_MaterialDatabaseSelectionWidget.ui \
	src/QtExt_MsgBox.ui \
	src/QtExt_ReportPreview.ui \
	src/QtExt_ReportPreviewPageWidget.ui \
	src/QtExt_ValidatingLineEditUnit.ui

RESOURCES += \
	resources/QtExt.qrc

TRANSLATIONS += resources/translations/QtExt_de.ts \
	resources/translations/QtExt_fr.ts \
	resources/translations/QtExt_it.ts \
	resources/translations/QtExt_es.ts \
	resources/translations/QtExt_cz.ts
