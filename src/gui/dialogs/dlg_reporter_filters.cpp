//=========================================================================
// Name:            dlg_reporter_filters.cpp
// Purpose:         Edits one of the FreeDV Reporter window's Saved Filters
//                  (issue #1101).
//
// Authors:         Mooneer Salem
// License:
//
//  All rights reserved.
//
//  This program is free software; you can redistribute it and/or modify
//  it under the terms of the GNU General Public License version 2.1,
//  as published by the Free Software Foundation.  This program is
//  distributed in the hope that it will be useful, but WITHOUT ANY
//  WARRANTY; without even the implied warranty of MERCHANTABILITY or
//  FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
//  for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program; if not, see <http://www.gnu.org/licenses/>.
//
//=========================================================================

#include "dlg_reporter_filters.h"

#include <algorithm>
#include <utility>

#include <wx/tokenzr.h>

#include "../util/ReporterFilterStore.h"

SaveFilterDialog::SaveFilterDialog(wxWindow* parent, wxString const& introduction, wxString const& name,
                                   wxString const& description, std::vector<wxString> const& conditions,
                                   wxString const& note, Save save)
    : wxDialog(parent, wxID_ANY, _("Save Filter"), wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE)
    , save_(std::move(save))
{
    SetName("saveFilter");

    const int LABEL_FLAGS = static_cast<int>(wxALIGN_CENTER_VERTICAL);
    auto sizer = new wxBoxSizer(wxVERTICAL);
    auto introductionText = new wxStaticText(this, wxID_ANY, wxControl::EscapeMnemonics(introduction));
    introductionText->SetName("saveFilter.introduction");
    sizer->Add(introductionText, 0, wxLEFT | wxRIGHT | wxTOP, FromDIP(10));

    auto fields = new wxFlexGridSizer(2, FromDIP(5), FromDIP(5));
    fields->AddGrowableCol(1);

    fields->Add(new wxStaticText(this, wxID_ANY, _("Name:")), 0, LABEL_FLAGS);
    name_ = new wxTextCtrl(this, wxID_ANY, name);
    name_->SetName("saveFilter.name");
    name_->SetMaxLength(ReporterFilterStore::MAX_NAME_LENGTH);
    fields->Add(name_, 0, wxEXPAND);

    fields->Add(new wxStaticText(this, wxID_ANY, _("Description:")), 0, LABEL_FLAGS);
    description_ = new wxTextCtrl(this, wxID_ANY, description);
    description_->SetName("saveFilter.description");
    description_->SetMaxLength(ReporterFilterStore::MAX_DESCRIPTION_LENGTH);
    description_->SetMinSize(wxSize(FromDIP(360), -1));
    description_->SetToolTip(_("Shown with the name in the Filter menu (optional)."));
    fields->Add(description_, 0, wxEXPAND);
    sizer->Add(fields, 0, wxEXPAND | wxALL, FromDIP(10));

    sizer->Add(new wxStaticText(this, wxID_ANY, _("Shows only stations that match ALL of these:")), 0,
               wxLEFT | wxRIGHT, FromDIP(10));
    wxString lines;
    for (auto& condition : conditions)
    {
        if (!lines.IsEmpty()) lines += "\n";
        lines += condition;
    }
    auto conditionsText = new wxStaticText(this, wxID_ANY, wxControl::EscapeMnemonics(lines));
    conditionsText->SetName("saveFilter.conditions");
    sizer->Add(conditionsText, 0, wxLEFT | wxRIGHT | wxTOP, FromDIP(10));
    if (!note.IsEmpty())
    {
        auto noteText = new wxStaticText(this, wxID_ANY, wxControl::EscapeMnemonics(note));
        noteText->SetName("saveFilter.note");
        sizer->Add(noteText, 0, wxLEFT | wxRIGHT | wxTOP, FromDIP(10));
    }

    // (Room for what's wrong with the name, so the dialog doesn't change size.)
    status_ = new wxStaticText(this, wxID_ANY, " ");
    status_->SetName("saveFilter.status");
    sizer->Add(status_, 0, wxEXPAND | wxALL, FromDIP(10));

    auto buttons = new wxStdDialogButtonSizer();
    saveButton_ = new wxButton(this, wxID_SAVE);
    saveButton_->SetName("saveFilter.btnSave");
    auto cancelButton = new wxButton(this, wxID_CANCEL);
    cancelButton->SetName("saveFilter.btnCancel");
    buttons->AddButton(saveButton_);
    buttons->AddButton(cancelButton);
    buttons->Realize();
    sizer->Add(buttons, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    saveButton_->SetDefault();

    SetSizerAndFit(sizer);
    CentreOnParent();

    name_->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { updateState_(); });
    saveButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (save_(*this)) EndModal(wxID_SAVE);
    });
    updateState_();
    name_->SetFocus();
    name_->SelectAll();
}

wxString SaveFilterDialog::getName() const
{
    return name_->GetValue().Strip(wxString::both);
}

wxString SaveFilterDialog::getDescription() const
{
    return description_->GetValue().Strip(wxString::both);
}

void SaveFilterDialog::updateState_()
{
    wxString problem = ReporterFilterStore::NameProblem(getName());
    status_->SetLabel(problem.IsEmpty() ? wxString(" ") : wxControl::EscapeMnemonics(problem));
    saveButton_->Enable(problem.IsEmpty());
}

QuickFilterValueDialog::QuickFilterValueDialog(wxWindow* parent, wxString const& prompt, wxString const& value,
                                               bool upperCase, std::vector<wxString> const& choices,
                                               bool severalValues, bool canRemove, CountShown countShown)
    : wxDialog(parent, wxID_ANY, _("Quick Filter"), wxDefaultPosition, wxDefaultSize,
               wxDEFAULT_DIALOG_STYLE)
    , countShown_(std::move(countShown))
{
    SetName("quickFilter");

    auto sizer = new wxBoxSizer(wxVERTICAL);
    auto promptText = new wxStaticText(this, wxID_ANY, prompt);
    sizer->Add(promptText, 0, wxALL, FromDIP(10));

    // (A callsign isn't put in upper case as it's typed: ForceUpper() on GTK
    // leaves the cursor before each character, so "GM" came out as "MG". It's
    // upper case when it's used, and in the count below.)
    wxString initial = upperCase ? value.Upper() : value;
    wxControl* box = nullptr;
    if (choices.empty())
    {
        auto text = new wxTextCtrl(this, wxID_ANY, initial);
        value_ = text;
        box = text;
    }
    else
    {
        auto list = new wxComboBox(this, wxID_ANY, initial, wxDefaultPosition, wxDefaultSize, 0, nullptr,
                                   static_cast<int>(wxCB_DROPDOWN));
        for (auto& choice : choices) list->Append(choice);
        list->ChangeValue(initial);
        if (severalValues) list->Bind(wxEVT_COMBOBOX, [this, list](wxCommandEvent&) { addChoice_(list); });
        else list->Bind(wxEVT_COMBOBOX, [this](wxCommandEvent&) { valueChanged_(); });
        value_ = list;
        box = list;
    }
    box->SetName("quickFilter.value");
    // (Wide enough for several callsigns.)
    box->SetMinSize(wxSize(FromDIP(300), -1));
    sizer->Add(box, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(10));

    // (Room for the count before it's worked out, so the dialog doesn't
    // change size.)
    count_ = new wxStaticText(this, wxID_ANY, " ");
    count_->SetName("quickFilter.count");
    sizer->Add(count_, 0, wxEXPAND | wxALL, FromDIP(10));

    auto buttons = new wxBoxSizer(wxHORIZONTAL);
    if (canRemove)
    {
        auto removeButton = new wxButton(this, wxID_REMOVE, _("Remove"));
        removeButton->SetName("quickFilter.btnRemove");
        removeButton->SetToolTip(_("Removes this condition from the Quick Filter."));
        removeButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_REMOVE); });
        buttons->Add(removeButton, 0, wxALIGN_CENTER_VERTICAL);
    }
    buttons->AddStretchSpacer();
    buttons->Add(CreateStdDialogButtonSizer(wxOK | wxCANCEL), 0, wxALIGN_CENTER_VERTICAL);
    sizer->Add(buttons, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    SetSizerAndFit(sizer);
    CentreOnParent();

    shown_ = before_ = initial;
    box->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { valueChanged_(); });
    updateCount_();
    box->SetFocus();
    value_->SelectAll();
}

wxString QuickFilterValueDialog::getValue() const
{
    return value_->GetValue();
}

void QuickFilterValueDialog::valueChanged_()
{
    wxString text = value_->GetValue();
    if (text != shown_) before_ = shown_;
    shown_ = text;
    updateCount_();
}

void QuickFilterValueDialog::addChoice_(wxComboBox* list)
{
    valueChanged_();

    // (The text may or may not have been changed to what's chosen already.)
    wxString chosen = list->GetStringSelection();
    wxString before = (shown_ == chosen ? before_ : shown_).Strip(wxString::both);
    bool already = false;
    wxStringTokenizer tokens(before, " ,\t", wxTOKEN_STRTOK);
    while (tokens.HasMoreTokens())
    {
        if (tokens.GetNextToken().CmpNoCase(chosen) == 0) already = true;
    }
    wxString combined = before;
    if (!already) combined += (combined.IsEmpty() ? "" : " ") + chosen;

    value_->ChangeValue(combined);
    value_->SetInsertionPointEnd();
    before_ = before;
    shown_ = combined;
    updateCount_();
}

void QuickFilterValueDialog::updateCount_()
{
    std::pair<int, int> counts;
    wxString text = " ";
    if (countShown_ && countShown_(getValue(), counts))
    {
        // TRANSLATORS: e.g. "Matches 12 of 40 stations".
        text = wxString::Format(_("Matches %d of %d stations"), counts.first, counts.second);
    }
    count_->SetLabel(text);
}
