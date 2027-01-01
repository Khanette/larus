#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_core/juce_core.h>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <shlobj.h>
 #include <objbase.h>
#endif

namespace
{

constexpr int kPayloadResourceId = 101;

struct PayloadView
{
    const void* data = nullptr;
    size_t size = 0;
};

PayloadView loadEmbeddedPayload()
{
    PayloadView pv;
#if JUCE_WINDOWS
    HMODULE hMod = GetModuleHandleW(nullptr);
    HRSRC hRes = FindResourceW(hMod, MAKEINTRESOURCEW(kPayloadResourceId), MAKEINTRESOURCEW(10));
    if (hRes != nullptr)
    {
        HGLOBAL hMem = LoadResource(hMod, hRes);
        if (hMem != nullptr)
        {
            pv.data = LockResource(hMem);
            pv.size = static_cast<size_t>(SizeofResource(hMod, hRes));
        }
    }
#endif
    return pv;
}

bool createWindowsShortcut(const juce::File& targetExe, const juce::File& lnkFile, const juce::String& desc)
{
#if JUCE_WINDOWS
    lnkFile.getParentDirectory().createDirectory();
    HRESULT hrCo = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IShellLinkW* psl = nullptr;
    bool ok = false;
    if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, reinterpret_cast<void**>(&psl))) && psl != nullptr)
    {
        psl->SetPath(targetExe.getFullPathName().toWideCharPointer());
        psl->SetWorkingDirectory(targetExe.getParentDirectory().getFullPathName().toWideCharPointer());
        psl->SetDescription(desc.toWideCharPointer());
        IPersistFile* ppf = nullptr;
        if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&ppf))) && ppf != nullptr)
        {
            ok = SUCCEEDED(ppf->Save(lnkFile.getFullPathName().toWideCharPointer(), TRUE));
            ppf->Release();
        }
        psl->Release();
    }
    if (SUCCEEDED(hrCo)) CoUninitialize();
    return ok;
#else
    juce::ignoreUnused(targetExe, lnkFile, desc);
    return false;
#endif
}

struct InstallConfig
{
    bool installVst3 = true;
    bool installVst2 = true;
    bool installStandalone = true;
    bool createShortcuts = true;
    juce::File vst3Dir { "C:/Program Files/Common Files/VST3" };
    juce::File vst2Dir { "C:/Program Files/Steinberg/VstPlugins" };
    juce::File standaloneDir { "C:/Program Files/Larus" };
};

bool runInstallation(const InstallConfig& cfg,
                     std::function<void(float progress, const juce::String& status)> onProgress,
                     juce::String& outError)
{
    auto payload = loadEmbeddedPayload();
    if (payload.data == nullptr || payload.size < 1024)
    {
        outError = "Embedded installer payload is missing or corrupted.";
        return false;
    }

    juce::MemoryInputStream memStream(payload.data, payload.size, false);
    juce::ZipFile zip(memStream);
    const int numEntries = zip.getNumEntries();
    if (numEntries <= 0)
    {
        outError = "Failed to open installer archive.";
        return false;
    }

    auto extractEntry = [&](int idx, const juce::File& destFile) -> bool
    {
        destFile.getParentDirectory().createDirectory();
        if (destFile.existsAsFile() && !destFile.deleteFile())
        {
            outError = "Could not overwrite locked file (close your DAW first): " + destFile.getFullPathName();
            return false;
        }
        auto in = std::unique_ptr<juce::InputStream>(zip.createStreamForEntry(idx));
        if (!in)
        {
            outError = "Failed to decompress entry: " + zip.getEntry(idx)->filename;
            return false;
        }
        juce::FileOutputStream out(destFile);
        if (!out.openedOk())
        {
            outError = "Permission denied writing to: " + destFile.getFullPathName();
            return false;
        }
        out.writeFromInputStream(*in, -1);
        out.flush();
        return true;
    };

    for (int i = 0; i < numEntries; ++i)
    {
        const auto* e = zip.getEntry(i);
        if (!e || e->filename.endsWith("/") || e->filename.endsWith("\\"))
            continue;

        juce::String fn = e->filename.replaceCharacter('\\', '/');
        float prog = static_cast<float>(i + 1) / static_cast<float>(numEntries + 1);

        if (cfg.installVst3 && fn.startsWithIgnoreCase("VST3/"))
        {
            juce::String rel = fn.substring(5);
            if (onProgress) onProgress(prog, "Installing VST3: " + rel);
            if (!extractEntry(i, cfg.vst3Dir.getChildFile(rel)))
                return false;
        }
        else if (cfg.installVst2 && fn.startsWithIgnoreCase("VSTi/"))
        {
            juce::String rel = fn.substring(5);
            if (onProgress) onProgress(prog, "Installing VST2 (VSTi): " + rel);
            if (!extractEntry(i, cfg.vst2Dir.getChildFile(rel)))
                return false;
        }
        else if (cfg.installStandalone && fn.startsWithIgnoreCase("Standalone/"))
        {
            juce::String rel = fn.substring(11);
            if (onProgress) onProgress(prog, "Installing Standalone: " + rel);
            if (!extractEntry(i, cfg.standaloneDir.getChildFile(rel)))
                return false;
        }
    }

    if (cfg.installStandalone && cfg.createShortcuts)
    {
        auto exe = cfg.standaloneDir.getChildFile("Larus.exe");
        if (exe.existsAsFile())
        {
            if (onProgress) onProgress(0.95f, "Creating Start Menu & Desktop shortcuts...");
            auto desk = juce::File::getSpecialLocation(juce::File::userDesktopDirectory).getChildFile("Larus.lnk");
            createWindowsShortcut(exe, desk, "Larus 40-Synth AI Studio Suite");

            auto startMenu = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                                 .getChildFile("Microsoft/Windows/Start Menu/Programs/Larus/Larus.lnk");
            createWindowsShortcut(exe, startMenu, "Larus 40-Synth AI Studio Suite");
        }
    }

    if (onProgress) onProgress(1.0f, "Installation Complete! Larus v1.4.0 is ready to play.");
    return true;
}

class LarusInstallerComponent : public juce::Component
{
public:
    LarusInstallerComponent()
    {
        setSize(580, 440);

        auto setupCheck = [this](juce::ToggleButton& tb, const juce::String& txt, bool on)
        {
            tb.setButtonText(txt);
            tb.setToggleState(on, juce::dontSendNotification);
            tb.setColour(juce::ToggleButton::textColourId, juce::Colour(0xFFF1F5F9));
            tb.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xFF38BDF8));
            addAndMakeVisible(tb);
        };

        setupCheck(vst3Check,       "VST3 Plugin (Recommended for Ableton, FL Studio, Cubase, Reaper)", true);
        setupCheck(vst2Check,       "VST2 / VSTi Plugin (.dll)", true);
        setupCheck(standaloneCheck, "Standalone Desktop Application (Larus.exe)", true);
        setupCheck(shortcutCheck,   "Create Desktop & Start Menu Shortcuts", true);

        auto setupEdit = [this](juce::TextEditor& ed, const juce::String& path)
        {
            ed.setText(path, false);
            ed.setFont(juce::FontOptions(12.0f));
            ed.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF0A0D12));
            ed.setColour(juce::TextEditor::textColourId, juce::Colour(0xFFE2E8F0));
            ed.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xFF323C4E));
            ed.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xFF38BDF8));
            addAndMakeVisible(ed);
        };

        setupEdit(vst3PathEdit,       "C:\\Program Files\\Common Files\\VST3");
        setupEdit(vst2PathEdit,       "C:\\Program Files\\Steinberg\\VstPlugins");
        setupEdit(standalonePathEdit, "C:\\Program Files\\Larus");

        auto setupBrowse = [this](juce::TextButton& b, juce::TextEditor& target)
        {
            b.setButtonText("...");
            b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF222835));
            b.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFFF1F5F9));
            b.onClick = [this, &target]()
            {
                chooser = std::make_unique<juce::FileChooser>("Select Installation Folder", juce::File(target.getText()));
                chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                     [&target](const juce::FileChooser& fc)
                                     {
                                         auto r = fc.getResult();
                                         if (r.isDirectory()) target.setText(r.getFullPathName(), false);
                                     });
            };
            addAndMakeVisible(b);
        };
        setupBrowse(browseVst3, vst3PathEdit);
        setupBrowse(browseVst2, vst2PathEdit);
        setupBrowse(browseStandalone, standalonePathEdit);

        statusLabel.setText("Ready to install Larus v1.4.0 (VST3 + VSTi + Standalone).", juce::dontSendNotification);
        statusLabel.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xFF96A4BA));
        addAndMakeVisible(statusLabel);

        installBtn.setButtonText("INSTALL LARUS");
        installBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF0284C7));
        installBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        installBtn.onClick = [this]() { handlePrimaryClick(); };
        addAndMakeVisible(installBtn);

        closeBtn.setButtonText("CANCEL");
        closeBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF222835));
        closeBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFFCBD5E1));
        closeBtn.onClick = []() { juce::JUCEApplication::getInstance()->systemRequestedQuit(); };
        addAndMakeVisible(closeBtn);
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        juce::ColourGradient bg(juce::Colour(0xFF1F2532), b.getTopLeft(),
                                juce::Colour(0xFF0E1117), b.getBottomLeft(), false);
        g.setGradientFill(bg);
        g.fillRect(b);

        // Brushed hardware micro-grain
        g.setColour(juce::Colours::white.withAlpha(0.018f));
        for (int y = 2; y < getHeight(); y += 2)
            g.drawHorizontalLine(y, 0.0f, b.getWidth());

        // Top studio header bar
        auto hdr = b.removeFromTop(74.0f);
        juce::ColourGradient hg(juce::Colour(0xFF252D3C), hdr.getTopLeft(),
                                juce::Colour(0xFF131720), hdr.getBottomLeft(), false);
        g.setGradientFill(hg);
        g.fillRect(hdr);
        g.setColour(juce::Colour(0xFF38BDF8));
        g.fillRect(0.0f, hdr.getBottom() - 2.0f, b.getWidth(), 2.0f);

        // Glowing hardware power jewel
        float cx = 36.0f, cy = 37.0f;
        g.setColour(juce::Colour(0xFF38BDF8).withAlpha(0.30f));
        g.fillEllipse(cx - 16.0f, cy - 16.0f, 32.0f, 32.0f);
        g.setColour(juce::Colour(0xFF38BDF8));
        g.fillEllipse(cx - 8.0f, cy - 8.0f, 16.0f, 16.0f);
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.fillEllipse(cx - 3.5f, cy - 4.5f, 4.0f, 3.5f);

        g.setColour(juce::Colour(0xFFF8FAFC));
        g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
        g.drawText("LARUS  v1.4.0", 62, 13, 280, 28, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xFF38BDF8));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("40-SYNTH AI STUDIO SUITE  |  585 PRESETS  |  WINDOWS x64", 63, 42, 480, 18, juce::Justification::centredLeft);

        // Progress Bar Bezel
        if (!progRect.isEmpty())
        {
            g.setColour(juce::Colour(0xFF07090D));
            g.fillRoundedRectangle(progRect, 4.0f);
            g.setColour(juce::Colour(0xFF323C4E));
            g.drawRoundedRectangle(progRect, 4.0f, 1.0f);
            if (progress > 0.001f)
            {
                auto fill = progRect.reduced(2.0f);
                fill.setWidth(fill.getWidth() * juce::jlimit(0.0f, 1.0f, progress));
                juce::ColourGradient pg(juce::Colour(0xFF38BDF8), fill.getTopLeft(),
                                        juce::Colour(0xFF34D399), fill.getTopRight(), false);
                g.setGradientFill(pg);
                g.fillRoundedRectangle(fill, 3.0f);
            }
        }
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(24, 18);
        r.removeFromTop(72);

        auto layoutRow = [&](juce::ToggleButton& cb, juce::TextEditor& ed, juce::TextButton& br)
        {
            cb.setBounds(r.removeFromTop(24));
            r.removeFromTop(3);
            auto row = r.removeFromTop(26);
            br.setBounds(row.removeFromRight(34));
            row.removeFromRight(6);
            ed.setBounds(row);
            r.removeFromTop(10);
        };

        layoutRow(vst3Check, vst3PathEdit, browseVst3);
        layoutRow(vst2Check, vst2PathEdit, browseVst2);
        layoutRow(standaloneCheck, standalonePathEdit, browseStandalone);

        shortcutCheck.setBounds(r.removeFromTop(24));
        r.removeFromTop(12);

        statusLabel.setBounds(r.removeFromTop(22));
        r.removeFromTop(6);
        progRect = r.removeFromTop(14).toFloat();
        r.removeFromTop(16);

        auto btnRow = r.removeFromBottom(36);
        installBtn.setBounds(btnRow.removeFromRight(170));
        btnRow.removeFromRight(10);
        closeBtn.setBounds(btnRow.removeFromRight(105));
    }

private:
    void handlePrimaryClick()
    {
        if (installedOk)
        {
            auto exe = juce::File(standalonePathEdit.getText()).getChildFile("Larus.exe");
            if (exe.existsAsFile())
                exe.startAsProcess();
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
            return;
        }

        InstallConfig cfg;
        cfg.installVst3       = vst3Check.getToggleState();
        cfg.installVst2       = vst2Check.getToggleState();
        cfg.installStandalone = standaloneCheck.getToggleState();
        cfg.createShortcuts   = shortcutCheck.getToggleState();
        cfg.vst3Dir           = juce::File(vst3PathEdit.getText().trim());
        cfg.vst2Dir           = juce::File(vst2PathEdit.getText().trim());
        cfg.standaloneDir     = juce::File(standalonePathEdit.getText().trim());

        installBtn.setEnabled(false);
        juce::String err;
        bool ok = runInstallation(cfg, [this](float p, const juce::String& st)
        {
            progress = p;
            statusLabel.setText(st, juce::dontSendNotification);
            repaint();
        }, err);

        installBtn.setEnabled(true);
        if (ok)
        {
            installedOk = true;
            statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xFF34D399));
            installBtn.setButtonText(cfg.installStandalone ? "LAUNCH LARUS" : "FINISH");
            installBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF059669));
            closeBtn.setButtonText("CLOSE");
        }
        else
        {
            statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xFFF43F5E));
            statusLabel.setText("Error: " + err, juce::dontSendNotification);
        }
        repaint();
    }

    juce::ToggleButton vst3Check, vst2Check, standaloneCheck, shortcutCheck;
    juce::TextEditor vst3PathEdit, vst2PathEdit, standalonePathEdit;
    juce::TextButton browseVst3, browseVst2, browseStandalone;
    juce::Label statusLabel;
    juce::TextButton installBtn, closeBtn;
    juce::Rectangle<float> progRect;
    float progress = 0.0f;
    bool installedOk = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

class LarusInstallerWindow : public juce::DocumentWindow
{
public:
    LarusInstallerWindow()
        : DocumentWindow("Larus v1.4.0 Setup", juce::Colour(0xFF141820), DocumentWindow::closeButton | DocumentWindow::minimiseButton)
    {
        setUsingNativeTitleBar(true);
        setContentOwned(new LarusInstallerComponent(), true);
        centreWithSize(getWidth(), getHeight());
        setResizable(false, false);
        setVisible(true);
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }
};

class LarusInstallerApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "Larus Setup"; }
    const juce::String getApplicationVersion() override { return "1.4.0"; }

    void initialise(const juce::String& commandLine) override
    {
        // Support silent CLI verification mode: --test-dir="D:/path"
        if (commandLine.contains("--test-dir="))
        {
            int idx = commandLine.indexOf("--test-dir=") + 11;
            juce::String target = commandLine.substring(idx).unquoted().trim();
            InstallConfig cfg;
            juce::File base(target);
            cfg.vst3Dir = base.getChildFile("VST3");
            cfg.vst2Dir = base.getChildFile("VSTi");
            cfg.standaloneDir = base.getChildFile("Standalone");
            cfg.createShortcuts = false;
            juce::String err;
            bool ok = runInstallation(cfg, nullptr, err);
            setApplicationReturnValue(ok ? 0 : 1);
            quit();
            return;
        }
        window = std::make_unique<LarusInstallerWindow>();
    }

    void shutdown() override { window.reset(); }

private:
    std::unique_ptr<LarusInstallerWindow> window;
};

} // namespace

START_JUCE_APPLICATION(LarusInstallerApp)
