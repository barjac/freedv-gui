//=========================================================================
// Name:            dlg_reporter_filters.h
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

#ifndef DLG_REPORTER_FILTERS_H
#define DLG_REPORTER_FILTERS_H

#include <functional>
#include <utility>
#include <vector>

#include <wx/wx.h>

// Asks for the name and description to save a filter under, showing the
// conditions it's going to have.
class SaveFilterDialog : public wxDialog
{
public:
    // Saves it, asking whatever needs to be asked. The dialog stays open if
    // this returns false.
    using Save = std::function<bool(SaveFilterDialog&)>;

    // The introduction says what saving does. The note, if there is one, is
    // shown below the conditions.
    SaveFilterDialog(wxWindow* parent, wxString const& introduction, wxString const& name,
                     wxString const& description, std::vector<wxString> const& conditions, wxString const& note,
                     Save save);

    wxString getName() const;
    wxString getDescription() const;

private:
    wxTextCtrl* name_;
    wxTextCtrl* description_;
    wxStaticText* status_;
    wxButton* saveButton_;
    Save save_;

    void updateState_();
};

// Asks for the value of a Quick Filter condition, set from a column's
// heading, saying how many stations it would leave listed as it's typed.
class QuickFilterValueDialog : public wxDialog
{
public:
    // How many stations a value would leave listed, of how many; false if
    // the value can't be used (e.g. a distance that isn't a number).
    using CountShown = std::function<bool(wxString const& value, std::pair<int, int>& counts)>;

    // If there are choices, they're listed as well as being able to type a
    // value. Choosing one replaces what's there or, if there can be several,
    // is added to it. If the condition's already set it can be removed:
    // ShowModal() then returns wxID_REMOVE.
    QuickFilterValueDialog(wxWindow* parent, wxString const& prompt, wxString const& value, bool upperCase,
                           std::vector<wxString> const& choices, bool severalValues, bool canRemove,
                           CountShown countShown);

    wxString getValue() const;

private:
    wxTextEntry* value_; // a text box or, with choices, a combo box
    wxStaticText* count_;
    CountShown countShown_;

    // What's in the box, and what was before the last change.
    wxString shown_;
    wxString before_;

    void valueChanged_();
    void addChoice_(wxComboBox* list);
    void updateCount_();
};

#endif // DLG_REPORTER_FILTERS_H
