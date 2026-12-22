#pragma once
#include "PresetManager.h"
#include "../../Shared/PanelSurface.h"

// The browser is a child of the editor, so it follows host scaling and never
// needs a separate top-level window. Only the Open File action uses a chooser.
class QinPresetBrowser final : public juce::Component, public juce::SettableTooltipClient
{
    friend struct QinSynthEditorTestAccess;
    using Entry = QinPresetManager::Entry;
    struct Column final : juce::ListBoxModel
    {
        juce::StringArray rows, details;
        juce::String path;
        std::function<void(int)> select;
        juce::ListBox list;

        Column()
        {
            list.setModel(this);
            list.setRowHeight(34);
            list.setColour(juce::ListBox::backgroundColourId,juce::Colour(0xff10151e));
        }
        int getNumRows() override { return rows.size(); }
        juce::String getTooltipForRow(int row) override { return rows[row]+"\n"+path; }
        void selectedRowsChanged(int row) override
        {
            if(row>=0 && row<rows.size() && select) select(row);
        }
        void paintListBoxItem(int row,juce::Graphics& g,int w,int h,bool selected) override
        {
            if(selected)
            {
                g.setColour(juce::Colour(0xff243e53));
                g.fillRoundedRectangle(2.f,1.f,float(w-4),float(h-2),5.f);
                g.setColour(juce::Colour(0xff8cdcff));
                g.fillRect(2,6,3,h-12);
            }
            g.setColour(selected ? juce::Colour(0xffa7e4ff) : juce::Colour(0xffe0e6ef));
            g.setFont(juce::FontOptions(14.f));
            const auto detail=details[row];
            g.drawText(rows[row],13,0,w-(detail.isEmpty()?22:124),h,juce::Justification::centredLeft);
            if(detail.isNotEmpty())
            {
                g.setColour(juce::Colour(0xffa9bcd0));
                g.setFont(juce::FontOptions(11.f));
                g.drawText(detail,w-110,0,98,h,juce::Justification::centredRight);
            }
        }
        void reset()
        {
            list.deselectAllRows();
            rows.clear();
            details.clear();
        }
    };

public:
    explicit QinPresetBrowser(QinPresetManager& source) : manager(source)
    {
        setTooltip(manager.folder().getFullPathName());
        for(auto& column:columns)
        {
            column.path=getTooltip();
            addAndMakeVisible(column.list);
        }
        for(int i=0;i<3;++i)
            columns[size_t(i)].select=[this,i](int) { if(!rebuilding) rebuild(i+1); };
        columns[3].select=[this](int row)
        {
            if(size_t(row)<matches.size()) load(sounds[matches[size_t(row)]]);
        };
        for(auto* button:{&close,&open,&folder,&refresh,&save})
        {
            addAndMakeVisible(*button);
            button->setColour(juce::TextButton::buttonColourId,juce::Colour(0xff293547));
            button->setColour(juce::TextButton::textColourOffId,juce::Colour(0xffe4efff));
            button->setTooltip(getTooltip());
        }
        close.onClick=[this] { setVisible(false); };
        open.onClick=[this] { chooseFile(); };
        folder.onClick=[this] { manager.folder().revealToUser(); };
        refresh.onClick=[this] { show(); };
        save.onClick=[this] { if(onSave) onSave(); };
        addAndMakeVisible(search);
        search.setTextToShowWhenEmpty("Search sounds",juce::Colour(0xffa3b4ca));
        search.setTooltip(getTooltip());
        search.onTextChange=[this] { rebuild(3); };
        search.onEscapeKey=[this] { setVisible(false); };
    }

    std::function<void()> onLoad,onSave;
    void show()
    {
        loadedName=manager.currentName();
        categories=manager.categories();
        sounds=manager.entries();
        search.setText({},false);
        rebuild(0);
        setVisible(true);
        toFront(false);
        repaint();
    }

    juce::String filter(size_t i) const
    {
        const auto& col=columns[i];
        const auto row=col.list.getSelectedRow();
        return row>0 ? col.rows[row] : juce::String();
    }

    void resized() override
    {
        int x=48;
        for(auto& column:columns)
        {
            const int w=&column==&columns.back() ? 302 : 166;
            column.list.setBounds(x,190,w,340);
            x+=w+8;
        }
        search.setBounds(468,112,290,31);
        close.setBounds(770,112,102,31);
        folder.setBounds(48,550,122,32);
        refresh.setBounds(180,550,94,32);
        open.setBounds(620,550,120,32);
        save.setBounds(750,550,122,32);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colours::black.withAlpha(.74f));
        panelSurface::drawBeveledPanel(g,{24,86,872,520},8,juce::Colour(0xff212937),juce::Colour(0xff526581));
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(23.f));
        g.drawText("Preset library",48,112,340,30,juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xffa7dfff));
        g.setFont(juce::FontOptions(12.f).withStyle("Bold"));
        int i=0;
        for(auto name:{"CATEGORY","SERIES","BANK","SOUND"})
        {
            const auto& list=columns[size_t(i++)].list;
            g.drawText(name,list.getX()+8,158,136,28,juce::Justification::centredLeft);
        }
        g.drawText(juce::String(int(matches.size()))+" sounds",715,158,145,28,juce::Justification::centredRight);
        if(matches.empty())
            g.drawText("No matching sounds",570,210,300,32,juce::Justification::centred);
        g.drawText(loadedName,290,550,315,32,juce::Justification::centred);
    }

private:
    void rebuild(int first)
    {
        const auto query=search.getText().trim();
        for(int i=first;i<=3;++i)
        {
            auto& col=columns[size_t(i)];
            col.reset();
            if(i<3) col.rows.add("All");
            else matches.clear();
            if(i==0) col.rows.addArray(categories);
            for(size_t n=0;n<sounds.size();++n)
            {
                const auto& entry=sounds[n];
                const juce::String fields[]={entry.category,entry.series,entry.bank};
                bool include=true;
                for(int j=0;j<i;++j)
                {
                    const auto choice=filter(size_t(j));
                    if(choice.isNotEmpty() && choice!=fields[j]) include=false;
                }
                if(!include) continue;
                if(i<3) col.rows.addIfNotAlreadyThere(fields[i]);
                else if(entry.name.containsIgnoreCase(query))
                {
                    matches.push_back(n);
                    col.rows.add(entry.name);
                    col.details.add(entry.bank+" / "+entry.category);
                }
            }
            col.list.updateContent();
            if(i<3)
            {
                const juce::ScopedValueSetter<bool> guard(rebuilding,true);
                col.list.selectRow(0,true,false);
            }
        }
        repaint();
    }

    void load(const Entry& entry)
    {
        if(manager.load(entry))
        {
            loadedName=manager.currentName();
            if(onLoad) onLoad();
            repaint();
        }
        else juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
            "Cannot load preset","Choose a valid Qin preset file.","OK",this);
    }

    void chooseFile()
    {
        chooser=std::make_unique<juce::FileChooser>("Load Qin preset",manager.folder(),"*.qinpreset");
        const juce::Component::SafePointer<QinPresetBrowser> safe(this);
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
            [safe](const juce::FileChooser& result)
            {
                const auto file=result.getResult();
                if(safe!=nullptr && file.existsAsFile())
                    safe->load({file.getFileNameWithoutExtension(),-1,file,{},{},{}});
            });
    }

    juce::String loadedName;
    bool rebuilding=false;
    QinPresetManager& manager;
    std::vector<Entry> sounds;
    std::vector<size_t> matches;
    juce::StringArray categories;
    std::array<Column,4> columns;
    juce::TextEditor search;
    juce::TextButton close {"Done"},open {"Open file..."},folder {"Show folder"},refresh {"Refresh"},save {"Save as..."};
    std::unique_ptr<juce::FileChooser> chooser;
};
