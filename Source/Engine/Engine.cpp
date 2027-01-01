#include "Engine.h"
#include "Backstage.h"
#include "Engines.h"
#include "Layer.h"
#include "Hold.h"
#include "Ghost.h"
#include "Master.h"
#include "PluginScanner.h"
#include "FactoryPresets.h"
#include "StylePresets.h"

namespace rig
{
//==============================================================================
bool MidiMapping::isGlobal() const noexcept
{
    return target == Target::Scene || target == Target::PresetNext || target == Target::PresetPrev
        || target == Target::Tuner || target == Target::MasterVolume;
}

juce::ValueTree MidiMapping::toState() const
{
    juce::ValueTree v ("Map");
    v.setProperty ("cc", cc, nullptr);
    v.setProperty ("ch", channel, nullptr);
    v.setProperty ("target", (int) target, nullptr);
    v.setProperty ("node", nodeId, nullptr);
    v.setProperty ("index", index, nullptr);
    v.setProperty ("latching", latching, nullptr);
    return v;
}

MidiMapping MidiMapping::fromState (const juce::ValueTree& v)
{
    MidiMapping m;
    m.cc = v.getProperty ("cc", -1);
    m.channel = v.getProperty ("ch", 0);
    m.target = (Target) (int) v.getProperty ("target", 0);
    m.nodeId = v.getProperty ("node").toString();
    m.index = v.getProperty ("index", 0);
    m.latching = v.getProperty ("latching", false);
    return m;
}

//==============================================================================
namespace
{
    /** Where each generic setting key lives in Rigsmith.ini. */
    struct IniKey { const char* key; const char* section; const char* name; };
    const IniKey iniKeys[] =
    {
        { "scanOnStartup",    "Plug-ins",  "ScanOnStartup" },
        { "pluginsScanned",   "Plug-ins",  "Scanned" },
        { "autoCategorise",   "Plug-ins",  "AutoCategorise" },
        { "fullScreen",       "Window",    "FullScreen" },
        { "libraryVisible",   "Window",    "ShowLibrary" },
        { "modVisible",       "Window",    "ShowModulation" },
        { "tooltips",         "Window",    "Tooltips" },
        { "tunerMode",        "Tuner",     "Mode" },
        { "tunerTuning",      "Tuner",     "Tuning" },
        { "tunerReference",   "Tuner",     "ReferenceA" },
        { "inspectorHeight",  "Window",    "PanelHeight" },
        { "randomUsePlugins", "Randomise", "UsePlugins" },
        { "randomSplits",     "Randomise", "AllowSplits" },
        { "instrument",       "General",   "Instrument" },
        { "accent",           "Window",    "Accent" },
    };

    std::pair<juce::String, juce::String> iniLocation (const juce::String& key)
    {
        for (auto& k : iniKeys)
            if (key == k.key) return { k.section, k.name };
        return { "General", key };
    }

    const char* folderSection (const juce::String& key)
    {
        if (key == "modelPaths") return "NAM Folders";
        if (key == "irPaths")    return "IR Folders";
        if (key == "modelFolder" || key == "irFolder" || key == "presetFolder") return "Folders";
        return "Folders";
    }

    juce::String pluginSection (const juce::AudioPluginFormat& f)
    {
        return (f.getName() == "VST" ? juce::String ("VST2") : f.getName()) + " Folders";
    }

    constexpr const char* exModels = "Randomise - excluded NAM models";
    constexpr const char* exIrs = "Randomise - excluded IRs";
    constexpr const char* exPlugins = "Randomise - excluded plug-ins";
    constexpr const char* exBuiltIns = "Randomise - excluded built-in effects";

    juce::String fileKey (const juce::File& f) { return f.getFullPathName().toLowerCase(); }
}

juce::File Engine::findSettingsFile()
{
    // tests (and power users) can point Rigsmith somewhere else
    const auto env = juce::SystemStats::getEnvironmentVariable ("RIGSMITH_INI", {});
    if (env.isNotEmpty()) return juce::File (env);

    // 1. portable copy: an ini next to Rigsmith.exe wins
    if (portableSettingsFile().existsAsFile()) return portableSettingsFile();

    // 2. %APPDATA%\Rigsmith\Rigsmith.ini, created there if it doesn't exist yet
    //    (not %TEMP%: Windows clears that out)
    return appDataSettingsFile();
}

juce::File Engine::portableSettingsFile()
{
    return juce::File::getSpecialLocation (juce::File::currentExecutableFile).getSiblingFile ("Rigsmith.ini");
}

juce::File Engine::appDataSettingsFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Rigsmith").getChildFile ("Rigsmith.ini");
}

bool Engine::moveSettingsTo (const juce::File& target)
{
    if (target == ini.getFile()) return true;
    const auto from = ini.getFile();
    ini.reloadIfChanged();
    const auto text = ini.toString();
    target.getParentDirectory().createDirectory();
    if (! target.replaceWithText (text, false, false, nullptr)) return false;
    // leaving portable mode: remove the copy beside the exe so it doesn't take over next time
    if (from == portableSettingsFile()) from.deleteFile();
    ini.setFile (target);
    loadExclusions();
    setCaptureCacheFile (target.getSiblingFile ("Rigsmith.captures"));
    return true;
}

Engine::Engine() : root (std::make_unique<Chain>())
{
    if (backstage)
    {
        // one that is only being tried out: no settings, no plug-in list, no timer
        unseen = true;
        for (auto& s : scenes) s = captureScene();
        return;
    }
    trace ("engine: start");
    juce::PropertiesFile::Options o;
    o.applicationName = "Rigsmith";
    o.filenameSuffix = ".settings";
    o.folderName = "Rigsmith";
    o.osxLibrarySubFolder = "Application Support";
    props.setStorageParameters (o);

    addPluginFormats (formatManager);   // VST3 (and VST2), never Rigsmith itself

    if (auto* s = props.getUserSettings())
        if (auto xml = s->getXmlValue ("pluginList"))
            knownPlugins.recreateFromXml (*xml);
    // the editor / processor picks the scanner (setupPluginScanning); never list Rigsmith itself
    for (auto& d : knownPlugins.getTypes())
        if (isRigsmithPlugin (d.fileOrIdentifier)) knownPlugins.removeType (d);

    trace ("engine: plug-in list loaded");
    openSettings();
    trace ("engine: settings open");
    setCaptureCacheFile (ini.getFile().getSiblingFile ("Rigsmith.captures"));
    captures.getPaths = [this] (bool irs) { return getPaths (irs ? "irPaths" : "modelPaths"); };
    PluginBlock::autoCategorise = getSetting ("autoCategorise", true);
    knownPlugins.addChangeListener (this);

    trace ("engine: loading default rig");
    loadDefaultRig();
    for (auto& s : scenes) s = captureScene();
    startTimerHz (100);
    trace ("engine: done");
}

Engine::~Engine()
{
    stopTimer();
    if (unseen) return;
    saveCaptureCache();
    knownPlugins.removeChangeListener (this);
}

void Engine::openSettings()
{
    ini.setFile (findSettingsFile());
    firstRun = ! ini.existed();
    ini.header = { "Rigsmith settings - read every time Rigsmith starts.",
                   "Safe to edit with Notepad while Rigsmith is closed. Delete it to reset everything.",
                   "Lists are numbered (Folder1=, Folder2=...). 1 = on, 0 = off.",
                   "The scanned plug-in list itself is cached in Rigsmith.settings in the same folder." };

    auto* old = props.getUserSettings();
    IniFile::Batch batch (ini);
    for (auto* sec : { "General", "Folders", "NAM Folders", "IR Folders", "VST3 Folders", "Plug-ins", "Window", "Randomise" })
        ini.addSection (sec);
   #ifdef JucePlugin_VersionString
    ini.set ("General", "Version", JucePlugin_VersionString);
   #endif

    if (! ini.existed() && old != nullptr)
    {
        // first run of v0.5: bring across everything the old settings file remembered
        for (auto& k : iniKeys)
            if (old->containsKey (k.key))
                ini.set (k.section, k.name, old->getValue (k.key) == "1" || old->getValue (k.key) == "true" ? "1"
                                         : old->getValue (k.key) == "0" || old->getValue (k.key) == "false" ? "0"
                                         : old->getValue (k.key));
        for (auto key : { "modelPaths", "irPaths" })
        {
            juce::FileSearchPath p (old->getValue (key));
            if (p.getNumPaths() == 0)
            {
                const juce::File single (old->getValue (juce::String (key) == "modelPaths" ? "modelFolder" : "irFolder"));
                if (single.isDirectory()) p.add (single);
            }
            juce::StringArray list;
            for (int i = 0; i < p.getNumPaths(); ++i) list.add (p.getRawString (i));
            if (! list.isEmpty()) ini.setList (folderSection (key), "Folder", list);
        }
        if (old->containsKey ("presetFolder")) ini.set ("Folders", "Presets", old->getValue ("presetFolder"));
        if (knownPlugins.getNumTypes() > 0) ini.set ("Plug-ins", "Scanned", "1");
    }

    // defaults, written out so they're easy to find and edit
    auto ensure = [this] (const char* section, const char* key, const juce::String& v)
    {
        if (! ini.has (section, key)) ini.set (section, key, v);
    };
    ensure ("Folders", "Presets", getFolder ("presetFolder").getFullPathName());
    ensure ("Plug-ins", "ScanOnStartup", "0");
    ensure ("Plug-ins", "Scanned", knownPlugins.getNumTypes() > 0 ? "1" : "0");
    ensure ("Plug-ins", "AutoCategorise", "1");
    ensure ("Window", "FullScreen", "0");
    ensure ("Window", "ShowLibrary", "1");
    ensure ("Randomise", "UsePlugins", "1");
    ensure ("Randomise", "AllowSplits", "1");

    for (auto* f : formatManager.getFormats())
    {
        if (! f->canScanForPlugins()) continue;
        const auto section = pluginSection (*f);
        if (ini.getList (section).isEmpty())
        {
            // seed from the scanner's last folders, or the standard locations
            auto p = old != nullptr ? juce::PluginListComponent::getLastSearchPath (*old, *f) : juce::FileSearchPath();
            if (p.getNumPaths() == 0) p = f->getDefaultLocationsToSearch();
            juce::StringArray list;
            for (int i = 0; i < p.getNumPaths(); ++i) list.add (p.getRawString (i));
            ini.setList (section, "Folder", list);
        }
        else if (old != nullptr)
            juce::PluginListComponent::setLastSearchPath (*old, *f, getPluginPaths (*f));   // the ini wins
    }
    for (auto key : { "modelPaths", "irPaths" })
        if (ini.getList (folderSection (key)).isEmpty())
            ini.setList (folderSection (key), "Folder", { getFolder (juce::String (key) == "modelPaths" ? "modelFolder" : "irFolder").getFullPathName() });

    for (auto* sec : { exBuiltIns, exModels, exIrs, exPlugins })
        if (ini.getList (sec).isEmpty())
            ini.setList (sec, juce::String (sec) == exPlugins ? "Plugin" : juce::String (sec) == exBuiltIns ? "Effect" : "File", {});

    loadExclusions();
}

void Engine::changeListenerCallback (juce::ChangeBroadcaster*)
{
    if (auto xml = knownPlugins.createXml())
        if (auto* s = props.getUserSettings())
        {
            s->setValue ("pluginList", xml.get());
            s->saveIfNeeded();
            // folders changed in the scanner window go back into the ini
            for (auto* f : formatManager.getFormats())
                if (f->canScanForPlugins())
                {
                    const auto p = juce::PluginListComponent::getLastSearchPath (*s, *f);
                    if (p.getNumPaths() > 0) setPluginPaths (*f, p);
                }
        }
    markPluginsScanned();
}

juce::File Engine::getFolder (const juce::String& key) const
{
    const auto name = key == "modelFolder" ? "Models" : key == "irFolder" ? "IRs" : key == "presetFolder" ? "Presets" : "";
    if (juce::String (name).isNotEmpty())
    {
        const juce::File f (ini.get ("Folders", name));
        if (f.isDirectory()) return f;
    }
    auto base = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Rigsmith");
    auto f = juce::String (name).isEmpty() ? base : base.getChildFile (name);
    f.createDirectory();
    return f;
}

void Engine::setFolder (const juce::String& key, const juce::File& f)
{
    const auto name = key == "modelFolder" ? "Models" : key == "irFolder" ? "IRs" : key == "presetFolder" ? "Presets"
                    : key == "blockPresetFolder" ? "BlockPresets" : key == "downloadFolder" ? "TONE3000" : key.toRawUTF8();
    if (f != juce::File()) f.createDirectory();
    ini.set ("Folders", name, f.getFullPathName());   // an empty File clears it (back to the default)
}

//==============================================================================
static constexpr const char* skippedSection = "Skipped Plug-ins";

void Engine::setupPluginScanning (bool standalone)
{
    if (unseen) return;
    // a plug-in that crashed the last in-process scan is still written down as "Scanning": skip it from now on
    const auto crashed = ini.get ("Plug-ins", "Scanning").trim();
    if (crashed.isNotEmpty())
    {
        auto skipped = getSkippedPlugins();
        skipped.addIfNotAlreadyThere (crashed);
        ini.setList (skippedSection, "Plugin", skipped);
        ini.set ("Plug-ins", "Scanning", "");
        scanCrashNotice = crashed;
    }

    // a plug-in that never finished loading last time (hung, or crashed Rigsmith): the dice leave it alone
    const auto hung = ini.get ("Plug-ins", "Loading").trim();
    if (hung.isNotEmpty())
    {
        ini.set ("Plug-in load times", hung.upToFirstOccurrenceOf ("|", false, false), "-3");
        ini.set ("Plug-ins", "Loading", "");
        loadHangNotice = hung.fromFirstOccurrenceOf ("|", false, false);
    }

    ScanPolicy policy;
    policy.isSkipped = [this] (const juce::String& f) { return getSkippedPlugins().contains (f, true); };
    policy.onCrashed = [this] (const juce::String& f)
    {
        auto skipped = getSkippedPlugins();
        skipped.addIfNotAlreadyThere (f);
        ini.setList (skippedSection, "Plugin", skipped);
    };
    policy.onStarting = [this] (const juce::String& f) { ini.set ("Plug-ins", "Scanning", f); };
    policy.onFinished = [this] { ini.set ("Plug-ins", "Scanning", ""); };

    // scanned here, in this process (a second copy of Rigsmith.exe looked like malware to antivirus);
    // the dead-man's pedal above skips anything that crashed, and Rigsmith itself is never scanned
    if (ini.get ("Plug-ins", "ScannerApp").isNotEmpty()) ini.set ("Plug-ins", "ScannerApp", "");   // from v0.10
    juce::ignoreUnused (standalone);
    knownPlugins.setCustomScanner (std::make_unique<InProcessScanner> (policy));
}

bool Engine::beginStartup()
{
   #ifdef JucePlugin_VersionString
    const juce::String version (JucePlugin_VersionString);
   #else
    const juce::String version ("dev");
   #endif
    startTraceLog (ini.getFile().getSiblingFile ("Rigsmith.log"),
                   "Rigsmith " + version + " - " + juce::Time::getCurrentTime().toString (true, true)
                   + " - " + juce::SystemStats::getOperatingSystemName());
    safeStart = ini.get ("General", "Starting") == "1";
    if (safeStart) trace ("the last start never finished: starting safe (fresh rig, no plug-in scan)");
    ini.set ("General", "Starting", "1");
    return safeStart;
}

void Engine::finishStartup()
{
    if (ini.get ("General", "Starting") == "1")
    {
        ini.set ("General", "Starting", "0");
        trace ("started");
    }
}

int Engine::getPluginLoadMs (const juce::PluginDescription& d) const
{
    const auto v = ini.get ("Plug-in load times", d.createIdentifierString());
    return v.isEmpty() ? -1 : v.getIntValue();
}

juce::StringArray Engine::getSkippedPlugins() const
{
    return ini.getList (skippedSection);
}

void Engine::clearSkippedPlugins()
{
    for (auto& f : getSkippedPlugins()) knownPlugins.removeFromBlacklist (f);
    ini.setList (skippedSection, "Plugin", {});
}

juce::String Engine::takeScanCrashNotice()
{
    auto s = scanCrashNotice;
    scanCrashNotice.clear();
    return s;
}

bool Engine::addCaptures (Sweepable& sw, const juce::Array<juce::File>& more, juce::String& error)
{
    auto files = sw.getCaptureFiles();
    const auto current = files.isEmpty() ? juce::File() : files[sw.getNearestCapture()];
    const float pos = sw.getCapturePosition();
    for (auto& f : more)
        if (sw.takesFile (f) && ! files.contains (f) && files.size() < maxSweep) files.add (f);
    if (files == sw.getCaptureFiles()) return true;
    const int at = files.indexOf (current);
    return sw.loadCaptures (files, at >= 0 && std::abs (pos - std::round (pos)) < 0.001f ? (float) at : pos, error);
}

juce::Array<juce::File> Engine::capturesInFolder (const juce::File& folder, bool irs)
{
    auto found = folder.findChildFiles (juce::File::findFiles, true, irs ? "*.wav;*.aif;*.aiff;*.flac" : "*.nam");
    std::sort (found.begin(), found.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFullPathName().compareNatural (b.getFullPathName()) < 0;
    });
    if (found.size() > maxSweep) found.removeRange (maxSweep, found.size());
    return found;
}

bool Engine::loadGear (Sweepable& nb, const juce::File& f, juce::String& error, bool diceOnly)
{
    juce::Array<juce::File> files;
    if (auto g = captures.groupFor (f); g != nullptr && g->size() > 1)
        for (auto& c : g->files)
            if (c == f || ! (diceOnly && isRandomExcluded (c))) files.add (c);
    if (! files.contains (f)) files = { f };
    // a big pack: the captures around the chosen one
    int at = files.indexOf (f);
    if (files.size() > maxSweep)
    {
        const int start = juce::jlimit (0, files.size() - maxSweep, at - maxSweep / 2);
        files.removeRange (start + maxSweep, files.size());
        files.removeRange (0, start);
        at = files.indexOf (f);
    }
    return nb.loadCaptures (files, (float) at, error);
}

juce::File Engine::getBlockPresetRoot() const
{
    const auto set = ini.get ("Folders", "BlockPresets").trim();
    if (set.isNotEmpty() && juce::File::isAbsolutePath (set)) return juce::File (set);
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Rigsmith").getChildFile ("Block Presets");
}

bool Engine::hasCustomDownloadFolder() const
{
    const auto set = ini.get ("Folders", "TONE3000").trim();
    return set.isNotEmpty() && juce::File::isAbsolutePath (set);
}

juce::File Engine::getDownloadFolder (bool irs) const
{
    // a folder of your choosing, or a TONE3000 folder inside your first NAM / IR folder,
    // so downloads sit with the rest of your captures
    if (hasCustomDownloadFolder()) return juce::File (ini.get ("Folders", "TONE3000").trim());
    const auto paths = getPaths (irs ? "irPaths" : "modelPaths");
    const juce::File first (paths.getRawString (0));
    return (first.isDirectory() ? first : getFolder (irs ? "irFolder" : "modelFolder")).getChildFile ("TONE3000");
}

juce::FileSearchPath Engine::getPaths (const juce::String& key) const
{
    juce::FileSearchPath p;
    for (auto& s : ini.getList (folderSection (key))) p.add (juce::File (s));
    p.removeNonExistentPaths();
    if (p.getNumPaths() == 0)
        p.add (getFolder (key == "modelPaths" ? "modelFolder" : "irFolder"));
    return p;
}

void Engine::setPaths (const juce::String& key, const juce::FileSearchPath& p)
{
    juce::StringArray list;
    for (int i = 0; i < p.getNumPaths(); ++i) list.add (p.getRawString (i));
    ini.setList (folderSection (key), "Folder", list);
    captures.rescan();
}

juce::FileSearchPath Engine::getPluginPaths (juce::AudioPluginFormat& f) const
{
    juce::FileSearchPath p;
    for (auto& s : ini.getList (pluginSection (f))) p.add (juce::File (s));
    if (p.getNumPaths() == 0) p = f.getDefaultLocationsToSearch();
    return p;
}

void Engine::setPluginPaths (juce::AudioPluginFormat& f, const juce::FileSearchPath& p)
{
    juce::StringArray list;
    for (int i = 0; i < p.getNumPaths(); ++i) list.add (p.getRawString (i));
    ini.setList (pluginSection (f), "Folder", list);
    if (auto* s = props.getUserSettings())
        juce::PluginListComponent::setLastSearchPath (*s, f, p);
}

bool Engine::hasScannedPlugins() const
{
    return ini.getBool ("Plug-ins", "Scanned", false);
}

void Engine::markPluginsScanned()
{
    IniFile::Batch b (ini);
    ini.set ("Plug-ins", "Scanned", "1");
    ini.set ("Plug-ins", "LastScan", juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H:%M"));
}

bool Engine::getSetting (const juce::String& key, bool def) const
{
    const auto [section, name] = iniLocation (key);
    return ini.getBool (section, name, def);
}

void Engine::setSetting (const juce::String& key, bool value)
{
    const auto [section, name] = iniLocation (key);
    ini.setBool (section, name, value);
}

void Engine::setBass (bool bass)
{
    if (bass == isBass()) return;
    setIntSetting ("instrument", bass ? 1 : 0);
    // the tuner follows: a guitar tuning becomes the bass's and the other way round
    const auto& tunings = PolyTuner::tunings();
    const int now = juce::jlimit (0, (int) tunings.size() - 1, getIntSetting ("tunerTuning", 0));
    const bool bassTuning = tunings[(size_t) now].midi.front() < 34;
    if (bass != bassTuning)
    {
        int pick = 0;
        for (int i = 0; i < (int) tunings.size(); ++i)
            if (tunings[(size_t) i].name.startsWith (bass ? "Bass (E A D G)" : "Standard")) { pick = i; break; }
        setIntSetting ("tunerTuning", pick);
        polyTuner.tuning.store (pick);
    }
}

int Engine::getIntSetting (const juce::String& key, int def) const
{
    const auto [section, name] = iniLocation (key);
    return ini.getInt (section, name, def);
}

void Engine::setIntSetting (const juce::String& key, int value)
{
    const auto [section, name] = iniLocation (key);
    ini.setInt (section, name, value);
}

//==============================================================================
void Engine::loadExclusions()
{
    excludedFiles.clear();
    excludedPlugins.clear();
    excludedPluginNames.clear();
    excludedBuiltIns.clear();
    for (auto& v : ini.getList (exBuiltIns))
        excludedBuiltIns.insert (v.trim().toLowerCase());
    for (auto* sec : { exModels, exIrs })
        for (auto& v : ini.getList (sec))
            excludedFiles[v.trim().toLowerCase()] = v.trim();
    // "Name (Maker) | identifier": the name is only there to make the file readable
    for (auto& v : ini.getList (exPlugins))
    {
        const auto id = v.containsChar ('|') ? v.fromLastOccurrenceOf ("|", false, false).trim() : v.trim();
        excludedPlugins.insert (id);
        excludedPluginNames[id] = v.upToLastOccurrenceOf ("|", false, false).trim();
    }
}

void Engine::saveExclusions()
{
    juce::StringArray models, irs, plugins;
    for (auto& [key, path] : excludedFiles)
        (key.endsWithIgnoreCase (".nam") ? models : irs).add (path);
    for (auto& id : excludedPlugins)
    {
        juce::String name = excludedPluginNames.count (id) ? excludedPluginNames[id] : juce::String();
        plugins.add (name.isNotEmpty() ? name + " | " + id : id);
    }
    models.sortNatural(); irs.sortNatural(); plugins.sortNatural();
    juce::StringArray builtIns;
    for (auto& t : excludedBuiltIns) builtIns.add (t);
    ++exclusionsVersion;
    IniFile::Batch b (ini);
    ini.setList (exBuiltIns, "Effect", builtIns);
    ini.setList (exModels, "File", models);
    ini.setList (exIrs, "File", irs);
    ini.setList (exPlugins, "Plugin", plugins);
}

bool Engine::isRandomExcluded (const juce::File& f) const
{
    return excludedFiles.count (fileKey (f)) > 0;
}

bool Engine::isRandomExcluded (const juce::PluginDescription& d) const
{
    return excludedPlugins.count (d.createIdentifierString()) > 0;
}

void Engine::setRandomExcluded (const juce::Array<juce::File>& files, bool excluded)
{
    ini.reloadIfChanged();
    loadExclusions();   // pick up changes another instance made
    for (auto& f : files)
    {
        if (excluded) excludedFiles[fileKey (f)] = f.getFullPathName();
        else excludedFiles.erase (fileKey (f));
    }
    saveExclusions();
}

void Engine::setRandomExcluded (const juce::Array<juce::PluginDescription>& descs, bool excluded)
{
    ini.reloadIfChanged();
    loadExclusions();
    for (auto& d : descs)
    {
        const auto id = d.createIdentifierString();
        if (excluded)
        {
            excludedPlugins.insert (id);
            excludedPluginNames[id] = d.name + (d.manufacturerName.isNotEmpty() ? " (" + d.manufacturerName + ")" : juce::String());
        }
        else { excludedPlugins.erase (id); excludedPluginNames.erase (id); }
    }
    saveExclusions();
}

bool Engine::isRandomExcluded (NodeType t) const
{
    return excludedBuiltIns.count (nodeTypeToString (t)) > 0;
}

void Engine::setRandomExcluded (const juce::Array<NodeType>& types, bool excluded)
{
    ini.reloadIfChanged();
    loadExclusions();
    for (auto t : types)
    {
        if (t == NodeType::Nam || t == NodeType::Ir || t == NodeType::Tuner || t == NodeType::Analyzer) continue;   // models / IRs have their own ticks
        if (excluded) excludedBuiltIns.insert (nodeTypeToString (t));
        else excludedBuiltIns.erase (nodeTypeToString (t));
    }
    saveExclusions();
}

int Engine::numRandomExcluded (int kind) const
{
    if (kind == 2) return (int) excludedPlugins.size();
    if (kind == 3) return (int) excludedBuiltIns.size();
    int n = 0;
    for (auto& kv : excludedFiles)
        if (kv.first.endsWithIgnoreCase (".nam") == (kind == 0)) ++n;
    return n;
}

void Engine::setAnalyzedNode (Node* n)
{
    visitNodes (*root, [] (Node& x) { x.tap = nullptr; });
    analyzer.reset();
    if (n != nullptr) n->tap = &analyzer;
}

juce::File Engine::getDeadMansPedalFile() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Rigsmith").getChildFile ("scan-in-progress.txt");
}

//==============================================================================
void Engine::prepare (double sr, int block)
{
    sampleRate = sr;
    blockSize = juce::jmax (16, block);
    {
        const juce::ScopedLock sl (lock);
        root->prepare (sampleRate, blockSize);
    }
    tuner.prepare (sr);
    polyTuner.prepare (sr);
    keyBuffer.assign ((size_t) blockSize, 0.0f);
    duckGain.assign ((size_t) juce::jmax (4096, blockSize * 2), 1.0f);
    {
        const juce::ScopedLock sl (lock);
        buses.prepare (blockSize);
    }
    {
        const juce::ScopedLock sl (lock);
        mods.prepare (sr, blockSize);
    }
    for (auto* v : { &inGain, &outGain, &inPanL, &inPanR, &outPanL, &outPanR, &outWidth })
        v->reset (sr, 0.02);
    limGain = 1.0f;
    reportedLatency = -1;
}

int Engine::getLatency() const noexcept { return root->getLatency(); }

void Engine::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, const IoChannels* io) noexcept
{
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        int type = -1, num = 0, val = 0;
        if (m.isController())        { type = 0; num = m.getControllerNumber(); val = m.getControllerValue(); }
        else if (m.isProgramChange()) { type = 1; num = m.getProgramChangeNumber(); }
        if (type >= 0 && midiFifo.getFreeSpace() > 0)
        {
            const auto packed = (juce::uint32) ((type << 24) | ((m.getChannel() & 0xff) << 16) | ((num & 0x7f) << 8) | (val & 0x7f));
            midiFifo.write (1).forEach ([&] (int idx) { midiData[(size_t) idx] = packed; });
        }
    }

    const int total = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || total == 0)
        return;

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);

    // --- the interface's channels, for split paths with their own input or output
    ioInputs.store (io != nullptr ? io->numInputs : 2, std::memory_order_relaxed);
    ioOutputs.store (io != nullptr ? io->numOutputs + 2 : 2, std::memory_order_relaxed);
    if (io != nullptr && io->inputs != nullptr)
        for (int k = 0; k < juce::jmin (io->numInputs, RigIo::maxChannels); ++k)
            if (io->inputs[k] != nullptr)
            {
                const auto r = juce::FloatVectorOperations::findMinAndMax (io->inputs[k], total);
                const float pk = juce::jmax (-r.getStart(), r.getEnd());
                if (pk > inputPeaks[(size_t) k].load (std::memory_order_relaxed)) inputPeaks[(size_t) k].store (pk, std::memory_order_relaxed);
            }
    struct IoScope
    {
        explicit IoScope (const IoChannels* c)
        {
            RigIo::inputs = c != nullptr ? c->inputs : nullptr;   RigIo::numInputs = c != nullptr ? c->numInputs : 0;
            RigIo::outputs = c != nullptr ? c->outputs : nullptr; RigIo::numOutputs = c != nullptr ? c->numOutputs : 0;
            RigIo::offset = 0;
        }
        ~IoScope() { RigIo::inputs = nullptr; RigIo::numInputs = 0; RigIo::outputs = nullptr; RigIo::numOutputs = 0; RigIo::offset = 0; }
    } ioScope (io);
    // the notes, for Synsmith's Synth and Sampler blocks
    struct MidiScope
    {
        explicit MidiScope (const juce::MidiBuffer& m) { RigMidi::events = &m; }
        ~MidiScope() { RigMidi::events = nullptr; }
    } midiScope (midi);

    // --- input routing
    switch (inputMode.load())
    {
        case Input1:   juce::FloatVectorOperations::copy (R, L, total); break;
        case Input2:   juce::FloatVectorOperations::copy (L, R, total); break;
        case InputSum: juce::FloatVectorOperations::add (L, R, total); juce::FloatVectorOperations::copy (R, L, total); break;
        default: break;
    }

    // --- input stage: gain, balance, polarity
    {
        const float g = dbToGain (inputGainDb.load()) * (inputPhase.load() ? -1.0f : 1.0f);
        const float p = inputPan.load();
        inGain.setTargetValue (g);
        inPanL.setTargetValue (juce::jmin (1.0f, 1.0f - p));
        inPanR.setTargetValue (juce::jmin (1.0f, 1.0f + p));
        for (int i = 0; i < total; ++i)
        {
            const float gi = inGain.getNextValue();
            L[i] *= gi * inPanL.getNextValue();
            R[i] *= gi * inPanR.getNextValue();
        }
    }
    inMeter.write (L, R, total, 0.999f);
    inPeak.store (juce::jmax (inPeak.load(), inMeter.peakL.load(), inMeter.peakR.load()));
    if (tunerActive.load())
    {
        tuner.push (L, total);
        polyTuner.push (L, total);
    }

    // --- the rig, in chunks no larger than prepared
    // (with modulation running, in steps of 64 samples so the knobs move smoothly)
    {
        const juce::ScopedTryLock tl (lock);
        const bool modOn = tl.isLocked() && mods.isActive();
        if (modOn) mods.resolve (*root);
        const int step = modOn ? juce::jmin (blockSize, 64) : blockSize;
        const bool hearing = tl.isLocked() && mods.hears();
        if (hearing) for (int k = 0; k < ModMatrix::numTracks; ++k) mods.track (k).ear.begin (total);
        const double beatsPerSample = mods.hostBpm.load() / 60.0 / sampleRate;
        for (int off = 0; off < total; off += step)
        {
            const int len = juce::jmin (step, total - off);
            float* ptrs[2] = { L + off, R + off };
            juce::AudioBuffer<float> view (ptrs, 2, len);
            if (! tl.isLocked()) { view.clear(); continue; }
            const bool keyed = (int) keyBuffer.size() >= len;
            if (keyed)
            {
                for (int i = 0; i < len; ++i) keyBuffer[(size_t) i] = 0.5f * (ptrs[0][i] + ptrs[1][i]);
                RigKey::data = keyBuffer.data();
                RigKey::length = len;
            }
            std::array<const float*, 2> heard {};
            if (hearing) for (size_t k = 0; k < 2; ++k) if ((int) buses.heard[k].size() >= len) { mods.track ((int) k).ear.read (buses.heard[k].data(), len); heard[k] = buses.heard[k].data(); }
            if (! hearing && wasHearing) for (auto& h : buses.heard) std::fill (h.begin(), h.end(), 0.0f);
            wasHearing = hearing;
            if (duckDb.load() > 0.05f && (int) duckGain.size() >= off + len)
            {
                // how loud Track A is, against the loudest it has been lately: no threshold to set
                const float at = std::exp (-1.0f / (0.0015f * (float) sampleRate)), rel = std::exp (-1.0f / (juce::jmax (10.0f, duckReleaseMs.load()) * 0.001f * (float) sampleRate));
                const float top = std::exp (-1.0f / (6.0f * (float) sampleRate)), depth = duckDb.load();
                for (int i = 0; i < len; ++i)
                {
                    const float x = heard[0] != nullptr ? std::abs (heard[0][i]) : 0.0f;
                    duckTop = juce::jmax (x, duckTop * top, 0.01f);
                    const float to = juce::jmin (1.0f, x / duckTop * 1.4f);
                    duckEnv = to + (duckEnv - to) * (to > duckEnv ? at : rel);
                    duckGain[(size_t) (off + i)] = dbToGain (-depth * duckEnv);
                }
                duckNow.store (depth * duckEnv);
            }
            if (modOn && keyed)
                mods.process (keyBuffer.data(), len, hostPpq >= 0.0 ? hostPpq + off * beatsPerSample : -1.0, &midi, off, heard);
            RigIo::offset = off;
            RigIo::bpm = mods.hostBpm.load() > 0.0 ? mods.hostBpm.load() : (double) mods.bpm.load();   // no host: our own tempo
            RigIo::ppq = hostPpq >= 0.0 ? hostPpq : -1.0;
            ++buses.cycle; buses.hand = handBend.load (std::memory_order_relaxed);
            RigBuses::current = &buses;
            root->process (view, len);
            RigBuses::current = nullptr;
            RigKey::data = nullptr;
            RigKey::length = 0;
        }
    }

    if (tunerMute.load() && tunerActive.load())
        buffer.clear (0, 0, total), buffer.clear (1, 0, total);

    // --- making room for another track
    if (duckDb.load() > 0.05f && (int) duckGain.size() >= total)
        for (int i = 0; i < total; ++i) { L[i] *= duckGain[(size_t) i]; R[i] *= duckGain[(size_t) i]; }
    else { duckEnv = 0; duckNow.store (0.0f); }

    // --- output stage: width, balance, master
    {
        const float p = outputPan.load();
        outGain.setTargetValue (dbToGain (outputGainDb.load()));
        outPanL.setTargetValue (juce::jmin (1.0f, 1.0f - p));
        outPanR.setTargetValue (juce::jmin (1.0f, 1.0f + p));
        outWidth.setTargetValue (outputWidth.load() * 0.01f);
        for (int i = 0; i < total; ++i)
        {
            const float w = outWidth.getNextValue();
            const float mid = 0.5f * (L[i] + R[i]), side = 0.5f * (L[i] - R[i]) * w;
            const float g = outGain.getNextValue();
            L[i] = (mid + side) * g * outPanL.getNextValue();
            R[i] = (mid - side) * g * outPanR.getNextValue();
        }
    }

    // --- brickwall limiter: instant attack (nothing gets past the ceiling), smooth release, no latency
    const float ceiling = dbToGain (juce::jlimit (-24.0f, 0.0f, limiterCeilingDb.load()));
    if (limiterOn.load())
    {
        const float rel = 1.0f - std::exp (-1.0f / (juce::jmax (1.0f, limiterReleaseMs.load()) * 0.001f * (float) sampleRate));
        float minGain = 1.0f;
        int overs = 0;
        for (int i = 0; i < total; ++i)
        {
            const float pk = juce::jmax (std::abs (L[i]), std::abs (R[i]));
            const float target = pk > ceiling ? ceiling / pk : 1.0f;
            if (pk > ceiling) ++overs;
            limGain = target < limGain ? target : limGain + (target - limGain) * rel;
            L[i] = juce::jlimit (-ceiling, ceiling, L[i] * limGain);
            R[i] = juce::jlimit (-ceiling, ceiling, R[i] * limGain);
            minGain = juce::jmin (minGain, limGain);
        }
        limiterGrDb.store (juce::jmin (limiterGrDb.load(), gainToDb (minGain)));
        outMeter.overs.fetch_add (overs);
        outMeter.write (L, R, total, 2.0f);
    }
    else
    {
        limGain = 1.0f;
        outMeter.write (L, R, total, 0.999f);
    }
    outPeak.store (juce::jmax (outPeak.load(), outMeter.peakL.load(), outMeter.peakR.load()));
}

void Engine::Meter::write (const float* l, const float* r, int n, float clipAt) noexcept
{
    float pl = 0, pr = 0;
    double sl = 0, sr = 0;
    int o = 0;
    for (int i = 0; i < n; ++i)
    {
        const float a = std::abs (l[i]), b = std::abs (r[i]);
        pl = juce::jmax (pl, a); pr = juce::jmax (pr, b);
        sl += (double) a * a; sr += (double) b * b;
        if (a >= clipAt || b >= clipAt) ++o;
    }
    peakL.store (juce::jmax (peakL.load(), pl));
    peakR.store (juce::jmax (peakR.load(), pr));
    rmsL.store ((float) std::sqrt (sl / juce::jmax (1, n)));
    rmsR.store ((float) std::sqrt (sr / juce::jmax (1, n)));
    if (o > 0) overs.fetch_add (o);
}

//==============================================================================
void Engine::timerCallback()
{
    while (midiFifo.getNumReady() > 0)
    {
        juce::uint32 packed = 0;
        midiFifo.read (1).forEach ([&] (int idx) { packed = midiData[(size_t) idx]; });
        handleMidi ((int) (packed >> 24), (int) ((packed >> 16) & 0xff), (int) ((packed >> 8) & 0x7f), (int) (packed & 0x7f));
    }

    const int hs = pendingHostScene.exchange (-1);
    if (hs >= 0 && hs != activeScene)
        setScene (hs);

    if (tick % 20 == 0) updateAutoSkips();   // models loaded, blocks bypassed...
    if (tick % 3 == 0 && mods.isActive()) mods.analysePitch();
    if (tick % 50 == 0) pruneModRoutes();
    if (tick % 10 == 0) lookForTracks();
    if (++tick % 10 == 0)
    {
        const int lat = getLatency();
        if (lat != reportedLatency)
        {
            reportedLatency = lat;
            if (onLatencyChanged) onLatencyChanged (lat);
        }
    }
}

//==============================================================================
bool Engine::trackInUse (int which) const
{
    if (! mods.track (which).ear.set()) return false;
    if (which == 0 && duckDb.load() > 0.05f) return true;
    for (auto& r : mods.routes) if (r.source == ModMatrix::firstTrack + which) return true;
    std::function<bool (const Node&)> any = [&] (const Node& n)
    {
        if (auto* c = dynamic_cast<const Chain*> (&n)) { for (auto& k : c->nodes) if (any (*k)) return true; return false; }
        if (auto* s = dynamic_cast<const Split*> (&n)) { for (auto& b : s->branches) if (any (*b->chain)) return true; return false; }
        if (auto* l = dynamic_cast<const LayerBlock*> (&n)) return juce::roundToInt (l->getBase (LayerBlock::pModBy)) == 5 + which;
        if (auto* o = dynamic_cast<const ObjectBlock*> (&n)) return juce::roundToInt (o->getBase (ObjectBlock::pBy)) == 1 + which;
        return false;
    };
    return any (*root);
}

void Engine::hearTrack (int which, const juce::String& ref)
{
    if (! juce::isPositiveAndBelow (which, ModMatrix::numTracks)) return;
    { const juce::ScopedLock sl (lock); mods.track (which).ear.listenTo (ref); }
    lookForTracks();
}

int Engine::addModRoute (int source, const juce::String& target, int param, float amount)
{
    if (! juce::isPositiveAndBelow (source, ModMatrix::numSources) || target.isEmpty()) return -1;
    int index = -1;
    {
        const juce::ScopedLock sl (lock);
        for (size_t i = 0; i < mods.routes.size(); ++i)
            if (mods.routes[i].source == source && mods.routes[i].target == target && mods.routes[i].param == param)
            {
                mods.routes[i].amount = amount;
                index = (int) i;
            }
        if (index < 0 && (int) mods.routes.size() < ModMatrix::maxRoutes)
        {
            mods.routes.push_back ({ source, target, param, juce::jlimit (-1.0f, 1.0f, amount) });
            index = (int) mods.routes.size() - 1;
        }
        mods.routesChanged();
    }
    markDirty();
    return index;
}

void Engine::removeModRoute (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) mods.routes.size())) return;
    {
        const juce::ScopedLock sl (lock);
        const auto r = mods.routes[(size_t) index];
        mods.routes.erase (mods.routes.begin() + index);
        if (mods.routesTo (r.target, r.param).empty())
            if (auto* b = findModTarget (r.target)) b->unmodulate (r.param);
        mods.routesChanged();
    }
    markDirty();
}

void Engine::removeModRoutesTo (const juce::String& target, int param)
{
    for (int i = (int) mods.routes.size(); --i >= 0;)
        if (mods.routes[(size_t) i].target == target && mods.routes[(size_t) i].param == param) removeModRoute (i);
}

void Engine::removeModRoutesFrom (int source)
{
    for (int i = (int) mods.routes.size(); --i >= 0;)
        if (mods.routes[(size_t) i].source == source) removeModRoute (i);
}

Block* Engine::findModTarget (const juce::String& target)
{
    if (auto* m = mods.sourceFromTarget (target)) return m;
    if (target == "play") return &mods.play;
    return dynamic_cast<Block*> (findNode (target));
}

juce::String Engine::describeModTarget (const juce::String& target, int param)
{
    auto* b = findModTarget (target);
    if (b == nullptr) return "(gone)";
    const auto pname = juce::isPositiveAndBelow (param, b->numParams()) ? b->getSpecs()[(size_t) param].name : juce::String ("?");
    auto name = b->getName();
    if (auto* nb = dynamic_cast<NamBlock*> (b)) name = nb->getInfo().loaded ? juce::String ("Amp") : name;
    return name + " > " + pname;
}

void Engine::pruneModRoutes()
{
    // routes to blocks that have been deleted (the dice, a replace...)
    for (int i = (int) mods.routes.size(); --i >= 0;)
        if (findModTarget (mods.routes[(size_t) i].target) == nullptr)
        {
            const juce::ScopedLock sl (lock);
            mods.routes.erase (mods.routes.begin() + i);
            mods.routesChanged();
        }
}

void Engine::handleMidi (int type, int channel, int number, int value)
{
    if (type == 1)
    {
        auto files = getPresetFiles();
        if (juce::isPositiveAndBelow (number, files.size()))
            loadPreset (files[number]);
        return;
    }

    if (learning)
    {
        learning = false;
        learnProto.cc = number;
        learnProto.channel = 0;
        mappings.erase (std::remove_if (mappings.begin(), mappings.end(), [&] (const MidiMapping& m)
        {
            return m.target == learnProto.target && m.nodeId == learnProto.nodeId && m.index == learnProto.index;
        }), mappings.end());
        mappings.push_back (learnProto);
        markDirty();
        message ("Mapped CC " + juce::String (number) + " to " + describe (learnProto));
        listeners.call ([] (Listener& l) { l.midiMapChanged(); });
        return;
    }

    const int ch = juce::jlimit (1, 16, channel);
    const int previous = lastCcValue[ch - 1][number];
    lastCcValue[ch - 1][number] = (juce::uint8) value;

    for (const auto& m : mappings)
    {
        if (m.cc != number || (m.channel != 0 && m.channel != ch))
            continue;

        const bool continuous = m.target == MidiMapping::Target::BranchLevel || m.target == MidiMapping::Target::Blend
                             || m.target == MidiMapping::Target::Param || m.target == MidiMapping::Target::MasterVolume;
        if (continuous || m.latching)
            applyMapping (m, value);
        else if (value >= 64 && previous < 64)   // rising edge = one press
            applyMapping (m, 127);
        else if (value >= 64 && previous >= 64 && value == 127)  // switches that only ever send 127
            applyMapping (m, 127);
    }
}

void Engine::applyMapping (const MidiMapping& m, int value)
{
    const float v = (float) value / 127.0f;
    using T = MidiMapping::Target;

    switch (m.target)
    {
        case T::Scene:      if (value >= 64) setScene (m.index); return;
        case T::PresetNext: if (value >= 64) stepPreset (1); return;
        case T::PresetPrev: if (value >= 64) stepPreset (-1); return;
        case T::Tuner:
            if (value >= 64 || m.latching)
            {
                tunerActive = m.latching ? value >= 64 : ! tunerActive.load();
                listeners.call ([] (Listener& l) { l.tunerToggled(); });
            }
            return;
        case T::MasterVolume: outputGainDb = juce::jmap (v, -40.0f, 6.0f); return;
        default: break;
    }

    auto* node = findNode (m.nodeId);
    if (node == nullptr) return;

    if (m.target == T::Bypass)
    {
        node->bypassed = m.latching ? value < 64 : ! node->bypassed.load();
    }
    else if (auto* s = dynamic_cast<Split*> (node))
    {
        if (m.target == T::BranchLevel)
            s->setLevel (m.index, v, true);
        else if (m.target == T::Blend && s->branches.size() >= 2)
        {
            s->branches[0]->level = 1.0f - v;
            s->branches[1]->level = v;
        }
    }
    else if (auto* pb = dynamic_cast<PluginBlock*> (node); pb != nullptr && m.target == T::Param && m.index >= 1000)
    {
        if (auto* inst = pb->getInstance())
        {
            auto params = inst->getParameters();
            if (juce::isPositiveAndBelow (m.index - 1000, params.size()))
                params[m.index - 1000]->setValueNotifyingHost (v);
        }
    }
    else if (auto* b = dynamic_cast<Block*> (node))
    {
        if (m.target == T::Param && juce::isPositiveAndBelow (m.index, b->numParams()))
        {
            const auto& sp = b->getSpecs()[(size_t) m.index];
            b->set (m.index, sp.min + (sp.max - sp.min) * v);
        }
    }

    storeScene();
    listeners.call ([] (Listener& l) { l.sceneChanged(); });
}

void Engine::startLearn (MidiMapping proto)
{
    learnProto = proto;
    learning = true;
    message ("MIDI learn: move a controller or press a footswitch for " + describe (proto));
}

void Engine::cancelLearn()
{
    learning = false;
    message ({});
}

void Engine::removeMapping (int index)
{
    if (juce::isPositiveAndBelow (index, (int) mappings.size()))
    {
        mappings.erase (mappings.begin() + index);
        markDirty();
        listeners.call ([] (Listener& l) { l.midiMapChanged(); });
    }
}

juce::String Engine::describe (const MidiMapping& m) const
{
    using T = MidiMapping::Target;
    auto nodeName = [this, &m]
    {
        auto* n = findNode (m.nodeId);
        return n != nullptr ? n->getName() : juce::String ("(missing block)");
    };
    switch (m.target)
    {
        case T::Scene:        return "Scene " + sceneNames[juce::jlimit (0, kNumScenes - 1, m.index)];
        case T::Bypass:       return "Bypass " + nodeName();
        case T::BranchLevel:  return nodeName() + " path " + juce::String::charToString ((juce::juce_wchar) ('A' + m.index)) + " level";
        case T::Blend:        return nodeName() + " A/B blend";
        case T::Param:
        {
            if (auto* pb = dynamic_cast<PluginBlock*> (findNode (m.nodeId)); pb != nullptr && m.index >= 1000 && pb->getInstance() != nullptr)
            {
                auto params = pb->getInstance()->getParameters();
                if (juce::isPositiveAndBelow (m.index - 1000, params.size()))
                    return pb->getName() + " " + params[m.index - 1000]->getName (32);
            }
            if (auto* b = dynamic_cast<Block*> (findNode (m.nodeId)))
                if (juce::isPositiveAndBelow (m.index, b->numParams()))
                    return b->getName() + " " + b->getSpecs()[(size_t) m.index].name;
            return nodeName();
        }
        case T::PresetNext:   return "Next preset";
        case T::PresetPrev:   return "Previous preset";
        case T::Tuner:        return "Tuner";
        case T::MasterVolume: return "Master volume";
    }
    return {};
}

//==============================================================================
Node* Engine::findNode (const juce::String& id) const
{
    Node* found = nullptr;
    if (id.isEmpty()) return nullptr;
    visitNodes (*root, [&] (Node& n) { if (found == nullptr && n.id == id) found = &n; });
    return found;
}

Engine::Location Engine::locate (const juce::String& id) const
{
    Location loc;
    visitNodes (*root, [&] (Node& n)
    {
        if (loc.chain != nullptr) return;
        if (auto* c = dynamic_cast<Chain*> (&n))
            for (int i = 0; i < (int) c->nodes.size(); ++i)
                if (c->nodes[(size_t) i]->id == id) { loc.chain = c; loc.index = i; return; }
    });
    return loc;
}

Split* Engine::findOwnerSplit (const Chain& chain, int* branchIndex) const
{
    Split* owner = nullptr;
    visitNodes (*root, [&] (Node& n)
    {
        if (owner != nullptr) return;
        if (auto* s = dynamic_cast<Split*> (&n))
            for (int i = 0; i < (int) s->branches.size(); ++i)
                if (s->branches[(size_t) i]->chain.get() == &chain)
                {
                    owner = s;
                    if (branchIndex != nullptr) *branchIndex = i;
                    return;
                }
    });
    return owner;
}

std::unique_ptr<Node> Engine::createNode (NodeType type) const
{
    switch (type)
    {
        case NodeType::Chain: return std::make_unique<Chain>();
        case NodeType::Split:
        {
            auto s = std::make_unique<Split>();
            for (int i = 0; i < 2; ++i)
            {
                s->branches.push_back (std::make_unique<Split::Branch>());
                s->branches.back()->level = 0.5f;
            }
            return s;
        }
        case NodeType::Nam:    return std::make_unique<NamBlock>();
        case NodeType::Ir:     return std::make_unique<IrBlock>();
        case NodeType::Gate:   return std::make_unique<GateBlock>();
        case NodeType::Eq:     return std::make_unique<EqBlock>();
        case NodeType::Gain:   return std::make_unique<GainBlock>();
        case NodeType::Comp:      return std::make_unique<CompBlock>();
        case NodeType::Limiter:   return std::make_unique<LimiterBlock>();
        case NodeType::Expander:  return std::make_unique<ExpanderBlock>();
        case NodeType::Transient: return std::make_unique<TransientBlock>();
        case NodeType::Swell:     return std::make_unique<SwellBlock>();
        case NodeType::Overdrive: return std::make_unique<OverdriveBlock>();
        case NodeType::Distortion: return std::make_unique<DistortionBlock>();
        case NodeType::BassDrive: return std::make_unique<BassDriveBlock>();
        case NodeType::Amp:
        {
            auto a = std::make_unique<AmpBlock>();
            if (isBass()) { a->set (AmpBlock::pModel, (float) AmpBlock::firstBassModel()); a->onChoiceChanged (AmpBlock::pModel); }
            return a;
        }
        case NodeType::Cab:
        {
            auto c = std::make_unique<CabBlock>();
            if (isBass()) { c->set (CabBlock::pCab, (float) CabBlock::firstBassCab()); c->set (CabBlock::pMic, 4.0f); }
            return c;
        }
        case NodeType::Fuzz:      return std::make_unique<FuzzBlock>();
        case NodeType::Boost:     return std::make_unique<BoostBlock>();
        case NodeType::Crusher:   return std::make_unique<CrusherBlock>();
        case NodeType::Punish:    return std::make_unique<PunishBlock>();
        case NodeType::Motion:    return std::make_unique<MotionBlock>();
        case NodeType::Wah:       return std::make_unique<WahBlock>();
        case NodeType::Chorus:    return std::make_unique<ChorusBlock>();
        case NodeType::Dimension: return std::make_unique<DimensionBlock>();
        case NodeType::Hold:      return std::make_unique<HoldBlock>();
        case NodeType::Ghost:     return std::make_unique<GhostBlock>();
        case NodeType::Flanger:   return std::make_unique<FlangerBlock>();
        case NodeType::Phaser:    return std::make_unique<PhaserBlock>();
        case NodeType::Tremolo:   return std::make_unique<TremoloBlock>();
        case NodeType::Vibe:      return std::make_unique<VibeBlock>();
        case NodeType::Rotary:    return std::make_unique<RotaryBlock>();
        case NodeType::Delay:     return std::make_unique<DelayBlock>();
        case NodeType::Reverb:    return std::make_unique<ReverbBlock>();
        case NodeType::Pitch:     return std::make_unique<PitchBlock>();
        case NodeType::AcousticBody: return std::make_unique<AcousticBodyBlock>();
        case NodeType::AcousticPre:  return std::make_unique<AcousticPreBlock>();
        case NodeType::VoiceStrip:   return std::make_unique<VoiceStripBlock>();
        case NodeType::DeEsser:      return std::make_unique<DeEsserBlock>();
        case NodeType::PitchCorrect: return std::make_unique<PitchCorrectBlock>();
        case NodeType::Harmonizer:   return std::make_unique<HarmonizerBlock>();
        case NodeType::Tuner:     return std::make_unique<TunerBlock>();
        case NodeType::Analyzer:  return std::make_unique<AnalyzerBlock>();
        case NodeType::TubeAmp:   return std::make_unique<TubeAmpBlock>();
        case NodeType::Send:      return std::make_unique<SendBlock>();
        case NodeType::Return:    return std::make_unique<ReturnBlock>();
        case NodeType::Synth:     return std::make_unique<SynthBlock>();
        case NodeType::Sampler:   return std::make_unique<SamplerBlock>();
        case NodeType::Engine:    return std::make_unique<EngineBlock>();
        case NodeType::Layer:     return std::make_unique<LayerBlock>();
        case NodeType::Master:    return std::make_unique<MasterBlock>();
        case NodeType::Cloud:     return std::make_unique<CloudBlock>();
        case NodeType::Object:    return std::make_unique<ObjectBlock>();
        case NodeType::Plugin: break;
    }
    return nullptr;
}

std::unique_ptr<Node> Engine::makeNode (NodeType type)
{
    switch (type)
    {
        case NodeType::Chain: return std::make_unique<Chain>();
        case NodeType::Split:
        {
            auto s = std::make_unique<Split>();
            for (int i = 0; i < 2; ++i)
            {
                s->branches.push_back (std::make_unique<Split::Branch>());
                s->branches.back()->level = 0.5f;
            }
            return s;
        }
        case NodeType::Nam:    return std::make_unique<NamBlock>();
        case NodeType::Ir:     return std::make_unique<IrBlock>();
        case NodeType::Gate:   return std::make_unique<GateBlock>();
        case NodeType::Eq:     return std::make_unique<EqBlock>();
        case NodeType::Gain:   return std::make_unique<GainBlock>();
        case NodeType::Comp:      return std::make_unique<CompBlock>();
        case NodeType::Limiter:   return std::make_unique<LimiterBlock>();
        case NodeType::Expander:  return std::make_unique<ExpanderBlock>();
        case NodeType::Transient: return std::make_unique<TransientBlock>();
        case NodeType::Swell:     return std::make_unique<SwellBlock>();
        case NodeType::Overdrive: return std::make_unique<OverdriveBlock>();
        case NodeType::Distortion: return std::make_unique<DistortionBlock>();
        case NodeType::BassDrive: return std::make_unique<BassDriveBlock>();
        case NodeType::Amp:
        {
            return std::make_unique<AmpBlock>();
        }
        case NodeType::Cab:
        {
            return std::make_unique<CabBlock>();
        }
        case NodeType::Fuzz:      return std::make_unique<FuzzBlock>();
        case NodeType::Boost:     return std::make_unique<BoostBlock>();
        case NodeType::Crusher:   return std::make_unique<CrusherBlock>();
        case NodeType::Punish:    return std::make_unique<PunishBlock>();
        case NodeType::Motion:    return std::make_unique<MotionBlock>();
        case NodeType::Wah:       return std::make_unique<WahBlock>();
        case NodeType::Chorus:    return std::make_unique<ChorusBlock>();
        case NodeType::Dimension: return std::make_unique<DimensionBlock>();
        case NodeType::Hold:      return std::make_unique<HoldBlock>();
        case NodeType::Ghost:     return std::make_unique<GhostBlock>();
        case NodeType::Flanger:   return std::make_unique<FlangerBlock>();
        case NodeType::Phaser:    return std::make_unique<PhaserBlock>();
        case NodeType::Tremolo:   return std::make_unique<TremoloBlock>();
        case NodeType::Vibe:      return std::make_unique<VibeBlock>();
        case NodeType::Rotary:    return std::make_unique<RotaryBlock>();
        case NodeType::Delay:     return std::make_unique<DelayBlock>();
        case NodeType::Reverb:    return std::make_unique<ReverbBlock>();
        case NodeType::Pitch:     return std::make_unique<PitchBlock>();
        case NodeType::AcousticBody: return std::make_unique<AcousticBodyBlock>();
        case NodeType::AcousticPre:  return std::make_unique<AcousticPreBlock>();
        case NodeType::VoiceStrip:   return std::make_unique<VoiceStripBlock>();
        case NodeType::DeEsser:      return std::make_unique<DeEsserBlock>();
        case NodeType::PitchCorrect: return std::make_unique<PitchCorrectBlock>();
        case NodeType::Harmonizer:   return std::make_unique<HarmonizerBlock>();
        case NodeType::Tuner:     return std::make_unique<TunerBlock>();
        case NodeType::Analyzer:  return std::make_unique<AnalyzerBlock>();
        case NodeType::TubeAmp:   return std::make_unique<TubeAmpBlock>();
        case NodeType::Send:      return std::make_unique<SendBlock>();
        case NodeType::Return:    return std::make_unique<ReturnBlock>();
        case NodeType::Synth:     return std::make_unique<SynthBlock>();
        case NodeType::Sampler:   return std::make_unique<SamplerBlock>();
        case NodeType::Engine:    return std::make_unique<EngineBlock>();
        case NodeType::Layer:     return std::make_unique<LayerBlock>();
        case NodeType::Master:    return std::make_unique<MasterBlock>();
        case NodeType::Cloud:     return std::make_unique<CloudBlock>();
        case NodeType::Object:    return std::make_unique<ObjectBlock>();
        case NodeType::Plugin: break;
    }
    return nullptr;
}

std::unique_ptr<Node> Engine::createPlugin (const juce::PluginDescription& desc, juce::String& error)
{
    trace ("loading plug-in: " + desc.name + " (" + desc.fileOrIdentifier + ")");
    // written down first: if it never comes back, the next start knows which one it was
    const auto key = desc.createIdentifierString();
    ini.set ("Plug-ins", "Loading", key + "|" + desc.name);
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    auto inst = formatManager.createPluginInstance (desc, sampleRate, blockSize, error);
    const int ms = (int) (juce::Time::getMillisecondCounterHiRes() - t0);
    ini.set ("Plug-ins", "Loading", "");
    ini.set ("Plug-in load times", key, juce::String (inst != nullptr ? juce::jmax (1, ms) : -2));
    trace (inst != nullptr ? "  loaded in " + juce::String (ms) + " ms" : "  failed: " + error);
    if (inst == nullptr)
        return nullptr;
    return std::make_unique<PluginBlock> (std::move (inst), desc);
}

void Engine::prepareNode (Node& n) { n.prepare (sampleRate, blockSize); }

void Engine::announceDeletion (Node& n)
{
    visitNodes (n, [this] (Node& x) { listeners.call ([&x] (Listener& l) { l.nodeWillBeDeleted (x); }); });
}

Node* Engine::insert (std::unique_ptr<Node> node, Chain& target, int index)
{
    if (node == nullptr) return nullptr;
    prepareNode (*node);
    auto* raw = node.get();
    {
        const juce::ScopedLock sl (lock);
        index = juce::jlimit (0, (int) target.nodes.size(), index < 0 ? (int) target.nodes.size() : index);
        target.nodes.insert (target.nodes.begin() + index, std::move (node));
    }
    storeScene();
    markDirty();
    notifyGraphChanged();
    return raw;
}

Node* Engine::replace (const juce::String& id, std::unique_ptr<Node> n, bool keepMappings)
{
    auto loc = locate (id);
    if (loc.chain == nullptr || n == nullptr) return nullptr;
    checkpoint();
    auto& slot = loc.chain->nodes[(size_t) loc.index];
    n->id = id;
    n->bypassed = slot->bypassed.load();
    n->locked = slot->locked.load();
    n->autoGain = slot->autoGain.load();
    if (n->autoGain.load())
    {
        n->autoGainDb = slot->autoGainDb.load();   // start from the old match, then measure the new block
        n->requestRelearn();
    }
    prepareNode (*n);
    auto* raw = n.get();
    std::unique_ptr<Node> old;
    {
        const juce::ScopedLock sl (lock);
        old = std::move (slot);
        slot = std::move (n);
    }
    announceDeletion (*old);
    old.reset();
    // mappings that pointed at parameters of the old block no longer make sense
    if (! keepMappings)
        mappings.erase (std::remove_if (mappings.begin(), mappings.end(), [&] (const MidiMapping& m)
        {
            return m.nodeId == id && m.target == MidiMapping::Target::Param;
        }), mappings.end());
    markDirty();
    notifyGraphChanged();
    return raw;
}

std::unique_ptr<Node> Engine::extract (const juce::String& id, Location* where)
{
    auto loc = locate (id);
    if (loc.chain == nullptr) return nullptr;
    if (where != nullptr) *where = loc;
    const juce::ScopedLock sl (lock);
    auto n = std::move (loc.chain->nodes[(size_t) loc.index]);
    loc.chain->nodes.erase (loc.chain->nodes.begin() + loc.index);
    return n;
}

bool Engine::swap (const juce::String& a, const juce::String& b)
{
    if (a == b) return false;
    auto la = locate (a), lb = locate (b);
    if (la.chain == nullptr || lb.chain == nullptr) return false;
    if (! canDropInto (a, *lb.chain) || ! canDropInto (b, *la.chain)) return false;
    checkpoint();
    {
        const juce::ScopedLock sl (lock);
        std::swap (la.chain->nodes[(size_t) la.index], lb.chain->nodes[(size_t) lb.index]);
    }
    markDirty();
    notifyGraphChanged();
    return true;
}

void Engine::installRoot (std::unique_ptr<Chain> r, const std::function<void (Chain&, Chain&)>& splice)
{
    if (r == nullptr) return;
    r->prepare (sampleRate, blockSize);
    {
        const juce::ScopedLock sl (lock);
        if (splice) splice (*root, *r);
        std::swap (root, r);
    }
    announceDeletion (*r);
    r.reset();
    mappings.erase (std::remove_if (mappings.begin(), mappings.end(), [this] (const MidiMapping& m)
    {
        return ! m.isGlobal() && findNode (m.nodeId) == nullptr;
    }), mappings.end());
    for (auto& s : scenes) s = captureScene();
    markDirty();
    notifyGraphChanged();
    listeners.call ([] (Listener& l) { l.presetChanged(); l.sceneChanged(); });
}

void Engine::remove (const juce::String& id)
{
    if (locate (id).chain == nullptr) return;
    checkpoint();
    auto n = extract (id);
    if (n == nullptr) return;
    announceDeletion (*n);
    mappings.erase (std::remove_if (mappings.begin(), mappings.end(), [&] (const MidiMapping& m) { return m.nodeId == id; }), mappings.end());
    n.reset();
    markDirty();
    notifyGraphChanged();
}

bool Engine::canDropInto (const juce::String& movingId, const Chain& target) const
{
    auto* moving = findNode (movingId);
    if (moving == nullptr) return false;
    bool inside = false;
    visitNodes (*moving, [&] (Node& n) { if (&n == &target) inside = true; });
    return ! inside;
}

bool Engine::move (const juce::String& id, Chain& target, int index)
{
    if (! canDropInto (id, target)) return false;
    auto loc = locate (id);
    if (loc.chain == nullptr) return false;
    {
        const juce::ScopedLock sl (lock);
        auto n = std::move (loc.chain->nodes[(size_t) loc.index]);
        loc.chain->nodes.erase (loc.chain->nodes.begin() + loc.index);
        if (index < 0) index = (int) target.nodes.size();   // the end, as insert takes it
        else if (loc.chain == &target && index > loc.index) --index;
        index = juce::jlimit (0, (int) target.nodes.size(), index);
        target.nodes.insert (target.nodes.begin() + index, std::move (n));
    }
    markDirty();
    notifyGraphChanged();
    return true;
}

static void stripIds (juce::ValueTree v)
{
    v.removeProperty ("id", nullptr);
    for (auto c : v) stripIds (c);
}

Node* Engine::duplicate (const juce::String& id)
{
    auto loc = locate (id);
    if (loc.chain == nullptr) return nullptr;
    auto state = loc.chain->nodes[(size_t) loc.index]->toState().createCopy();
    stripIds (state);
    return insert (buildNode (state), *loc.chain, loc.index + 1);
}

Split* Engine::addSplit (Chain& target, int index, int numBranches)
{
    auto s = std::make_unique<Split>();
    for (int i = 0; i < numBranches; ++i)
    {
        s->branches.push_back (std::make_unique<Split::Branch>());
        s->branches.back()->level = 1.0f / (float) numBranches;
    }
    return static_cast<Split*> (insert (std::move (s), target, index));
}

Split* Engine::wrapInSplit (const juce::String& id, int numBranches, bool copyToEveryPath)
{
    Location loc;
    auto n = extract (id, &loc);
    if (n == nullptr) return nullptr;
    juce::ValueTree copy;
    if (copyToEveryPath)
    {
        copy = n->toState().createCopy();
        stripIds (copy);
    }
    auto s = std::make_unique<Split>();
    for (int i = 0; i < numBranches; ++i)
    {
        s->branches.push_back (std::make_unique<Split::Branch>());
        s->branches.back()->level = 1.0f / (float) numBranches;
    }
    s->branches[0]->chain->nodes.push_back (std::move (n));
    if (copy.isValid())
        for (size_t i = 1; i < s->branches.size(); ++i)
            if (auto c = buildNode (copy.createCopy()))
            {
                c->prepare (sampleRate, blockSize);
                s->branches[i]->chain->nodes.push_back (std::move (c));
            }
    return static_cast<Split*> (insert (std::move (s), *loc.chain, loc.index));
}

void Engine::addBranch (Split& split)
{
    if ((int) split.branches.size() >= kMaxBranches)
    {
        message ("A split can have up to " + juce::String (kMaxBranches) + " paths");
        return;
    }
    auto b = split.makeBranch();
    {
        const juce::ScopedLock sl (lock);
        b->level = split.getMode() == SplitMode::Split ? 0.0f : 1.0f;
        split.branches.push_back (std::move (b));
    }
    if (split.getMode() == SplitMode::Split)
        split.setLevel ((int) split.branches.size() - 1, 1.0f / (float) split.branches.size(), true);
    storeScene();
    markDirty();
    notifyGraphChanged();
}

void Engine::removeBranch (Split& split, int index)
{
    if (! juce::isPositiveAndBelow (index, (int) split.branches.size()) || split.branches.size() <= 1)
        return;
    checkpoint();
    std::unique_ptr<Split::Branch> b;
    {
        const juce::ScopedLock sl (lock);
        b = std::move (split.branches[(size_t) index]);
        split.branches.erase (split.branches.begin() + index);
    }
    announceDeletion (*b->chain);
    b.reset();
    if (split.getMode() == SplitMode::Split)
        split.setMode (SplitMode::Split);  // renormalise to 100%
    storeScene();
    markDirty();
    notifyGraphChanged();
}

void Engine::unwrapSplit (Split& split)
{
    auto loc = locate (split.id);
    if (loc.chain == nullptr) return;
    checkpoint();
    std::unique_ptr<Node> old;
    {
        const juce::ScopedLock sl (lock);
        old = std::move (loc.chain->nodes[(size_t) loc.index]);
        loc.chain->nodes.erase (loc.chain->nodes.begin() + loc.index);
        auto& s = static_cast<Split&> (*old);
        if (! s.branches.empty())
        {
            auto& keep = s.branches[0]->chain->nodes;
            for (int i = 0; i < (int) keep.size(); ++i)
                loc.chain->nodes.insert (loc.chain->nodes.begin() + loc.index + i, std::move (keep[(size_t) i]));
            keep.clear();
        }
    }
    announceDeletion (*old);
    old.reset();
    markDirty();
    notifyGraphChanged();
}

bool Engine::updateAutoSkips()
{
    // An "Amp + Cab" capture already has its cabinet: a cab IR after it (in the same chain,
    // or on a path of a later split) switches itself out unless the user turned that off.
    bool changed = false;
    std::function<void (Chain&, Gear)> walk = [&] (Chain& c, Gear upstream)
    {
        for (auto& n : c.nodes)
        {
            if (auto* nb = dynamic_cast<NamBlock*> (n.get()))
            {
                if (! nb->bypassed.load() && nb->getFile() != juce::File()) upstream = nb->getGear();
            }
            else if (auto* ir = dynamic_cast<IrBlock*> (n.get()))
            {
                const bool skip = ir->skipAfterFullRig.load() && gearIncludesCab (upstream) && ir->getGear() != Gear::Space;
                if (ir->autoSkipped.exchange (skip) != skip) changed = true;
                if (! skip && ! ir->bypassed.load() && ir->getFile() != juce::File()) upstream = Gear::Cab;
            }
            else if (auto* cb = dynamic_cast<CabBlock*> (n.get()))
            {
                const bool skip = cb->skipAfterFullRig.load() && gearIncludesCab (upstream);
                if (cb->autoSkipped.exchange (skip) != skip) changed = true;
                if (! skip && ! cb->bypassed.load()) upstream = Gear::Cab;
            }
            else if (auto* sp = dynamic_cast<Split*> (n.get()))
            {
                for (auto& b : sp->branches) walk (*b->chain, upstream);
                upstream = Gear::Unknown;   // after the paths merge, nothing is certain
            }
        }
    };
    walk (*root, Gear::Unknown);
    return changed;
}

void Engine::notifyGraphChanged()
{
    updateAutoSkips();
    listeners.call ([] (Listener& l) { l.graphChanged(); });
}

void Engine::message (const juce::String& text)
{
    listeners.call ([&text] (Listener& l) { l.showMessage (text); });
}

void Engine::markDirty()
{
    if (! dirty)
    {
        dirty = true;
        listeners.call ([] (Listener& l) { l.presetChanged(); });
    }
}

//==============================================================================
juce::ValueTree Engine::captureScene() const
{
    juce::ValueTree s ("Scene");
    visitNodes (*root, [&] (Node& n)
    {
        if (&n == root.get()) return;
        juce::ValueTree e ("N");
        e.setProperty ("id", n.id, nullptr);
        e.setProperty ("bypass", n.bypassed.load(), nullptr);
        if (auto* sp = dynamic_cast<Split*> (&n))
        {
            juce::StringArray lv, mu;
            for (auto& b : sp->branches)
            {
                lv.add (juce::String (b->level.load(), 4));
                mu.add (b->mute.load() ? "1" : "0");
            }
            e.setProperty ("levels", lv.joinIntoString (","), nullptr);
            e.setProperty ("mutes", mu.joinIntoString (","), nullptr);
        }
        s.appendChild (e, nullptr);
    });
    return s;
}

void Engine::recallScene (const juce::ValueTree& s)
{
    for (auto e : s)
    {
        auto* n = findNode (e["id"].toString());
        if (n == nullptr) continue;
        n->bypassed = (bool) e["bypass"];
        if (auto* sp = dynamic_cast<Split*> (n))
        {
            auto lv = juce::StringArray::fromTokens (e["levels"].toString(), ",", {});
            auto mu = juce::StringArray::fromTokens (e["mutes"].toString(), ",", {});
            for (int i = 0; i < (int) sp->branches.size(); ++i)
            {
                if (i < lv.size()) sp->branches[(size_t) i]->level = lv[i].getFloatValue();
                if (i < mu.size()) sp->branches[(size_t) i]->mute = mu[i] == "1";
            }
        }
    }
}

void Engine::storeScene()
{
    scenes[activeScene] = captureScene();
}

void Engine::copySceneTo (int index)
{
    if (! juce::isPositiveAndBelow (index, kNumScenes)) return;
    storeScene();
    scenes[index] = captureScene();
    markDirty();
}

void Engine::setScene (int index)
{
    index = juce::jlimit (0, kNumScenes - 1, index);
    if (index == activeScene) return;
    storeScene();
    activeScene = index;
    if (scenes[index].isValid() && scenes[index].getNumChildren() > 0)
        recallScene (scenes[index]);
    else
        storeScene();
    if (onSceneChanged) onSceneChanged (index);
    listeners.call ([] (Listener& l) { l.sceneChanged(); });
}

//==============================================================================
std::unique_ptr<Node> Engine::createFromState (const juce::ValueTree& v) { return buildNode (v); }

static void syncAll (Node& n) { visitNodes (n, [] (Node& x) { x.syncEdits(); }); }

std::unique_ptr<Node> Engine::buildNode (const juce::ValueTree& v)
{
    const auto type = nodeTypeFromString (v["type"].toString());

    if (type == NodeType::Chain)
    {
        auto c = std::make_unique<Chain>();
        c->fromState (v);
        for (auto child : v)
            if (child.hasType ("Node"))
                if (auto n = buildNode (child))
                    c->nodes.push_back (std::move (n));
        syncAll (*c);
        return c;
    }

    if (type == NodeType::Split)
    {
        auto s = std::make_unique<Split>();
        s->fromState (v);
        for (auto bt : v)
        {
            if (! bt.hasType ("Branch")) continue;
            auto b = std::make_unique<Split::Branch>();
            b->level = (float) bt.getProperty ("level", 0.5f);
            b->pan = (float) bt.getProperty ("pan", 0.0f);
            b->mute = (bool) bt.getProperty ("mute", false);
            b->solo = (bool) bt.getProperty ("solo", false);
            b->phase = (bool) bt.getProperty ("phase", false);
            b->input = juce::jlimit (0, 12, (int) bt.getProperty ("input", 0));
            b->output = juce::jlimit (0, 6, (int) bt.getProperty ("output", 0));
            auto ct = bt.getChildWithName ("Node");
            if (ct.isValid())
            {
                auto built = buildNode (ct);
                if (auto* chain = dynamic_cast<Chain*> (built.get()))
                {
                    built.release();
                    b->chain.reset (chain);
                }
            }
            s->branches.push_back (std::move (b));
        }
        syncAll (*s);
        return s;
    }

    if (type == NodeType::Plugin)
    {
        auto desc = PluginBlock::descriptionFromState (v);
        std::unique_ptr<juce::AudioPluginInstance> inst;
        juce::String err;

        const juce::PluginDescription* match = nullptr;
        auto types = knownPlugins.getTypes();
        for (auto& t : types)
            if (t.uniqueId == desc.uniqueId && t.pluginFormatName == desc.pluginFormatName && t.name == desc.name)
                { match = &t; break; }
        if (match == nullptr)
            for (auto& t : types)
                if (t.name == desc.name && t.manufacturerName == desc.manufacturerName)
                    { match = &t; break; }

        if (match != nullptr) inst = formatManager.createPluginInstance (*match, sampleRate, blockSize, err);
        if (inst == nullptr && desc.fileOrIdentifier.isNotEmpty())
            inst = formatManager.createPluginInstance (desc, sampleRate, blockSize, err);
        if (inst == nullptr)
            message ("Missing plug-in: " + desc.name + " (" + desc.manufacturerName + ")");

        auto pb = std::make_unique<PluginBlock> (std::move (inst), match != nullptr ? *match : desc);
        pb->fromState (v);
        pb->syncEdits();
        return pb;
    }

    auto n = createNode (type);
    if (n != nullptr)
    {
        n->fromState (v);
        n->syncEdits();
    }
    return n;
}

juce::ValueTree Engine::getState (bool includeSession) const
{
    juce::ValueTree v ("Rigsmith");
    v.setProperty ("version", 1, nullptr);
    v.setProperty ("name", presetName, nullptr);
    v.setProperty ("scene", activeScene, nullptr);
    v.appendChild (root->toState(), nullptr);

    juce::ValueTree sc ("Scenes");
    for (int i = 0; i < kNumScenes; ++i)
    {
        auto s = (i == activeScene ? captureScene() : scenes[i]).createCopy();
        if (! s.isValid()) s = juce::ValueTree ("Scene");
        s.setProperty ("name", sceneNames[i], nullptr);
        sc.appendChild (s, nullptr);
    }
    v.appendChild (sc, nullptr);

    juce::ValueTree mm ("Midi");
    for (auto& m : mappings)
        if (includeSession || ! m.isGlobal())
            mm.appendChild (m.toState(), nullptr);
    v.appendChild (mm, nullptr);
    v.appendChild (mods.toState(), nullptr);

    if (includeSession)
    {
        juce::ValueTree s ("Session");
        s.setProperty ("inputMode", inputMode.load(), nullptr);
        s.setProperty ("inputGain", inputGainDb.load(), nullptr);
        s.setProperty ("outputGain", outputGainDb.load(), nullptr);
        s.setProperty ("limiter", limiterOn.load(), nullptr);
        s.setProperty ("inputPan", inputPan.load(), nullptr);
        s.setProperty ("inputPhase", inputPhase.load(), nullptr);
        s.setProperty ("outputPan", outputPan.load(), nullptr);
        s.setProperty ("outputWidth", outputWidth.load(), nullptr);
        s.setProperty ("ceiling", limiterCeilingDb.load(), nullptr);
        s.setProperty ("limiterRelease", limiterReleaseMs.load(), nullptr);
        for (int i = 0; i < ModMatrix::numTracks; ++i) if (const auto h = mods.track (i).ear.hears(); h.isNotEmpty()) s.setProperty (i == 0 ? "trackA" : "trackB", h, nullptr);
        if (duckDb.load() > 0.0f) { s.setProperty ("duck", duckDb.load(), nullptr); s.setProperty ("duckRelease", duckReleaseMs.load(), nullptr); }
        s.setProperty ("presetFile", presetFile.getFullPathName(), nullptr);
        s.setProperty ("dirty", dirty, nullptr);
        v.appendChild (s, nullptr);
    }
    return v;
}

void Engine::setState (const juce::ValueTree& v, bool includeSession)
{
    if (! v.hasType ("Rigsmith"))
        return;

    auto rootState = v.getChildWithName ("Node");
    std::unique_ptr<Chain> newRoot;
    if (rootState.isValid())
    {
        auto built = buildNode (rootState);
        if (auto* c = dynamic_cast<Chain*> (built.get()))
        {
            built.release();
            newRoot.reset (c);
        }
    }
    if (newRoot == nullptr)
        newRoot = std::make_unique<Chain>();

    newRoot->prepare (sampleRate, blockSize);
    {
        const juce::ScopedLock sl (lock);
        std::swap (root, newRoot);
        mods.fromState (v.getChildWithName ("Modulation"));
    }
    announceDeletion (*newRoot);
    newRoot.reset();

    presetName = v.getProperty ("name", "Untitled").toString();
    activeScene = juce::jlimit (0, kNumScenes - 1, (int) v.getProperty ("scene", 0));

    auto sc = v.getChildWithName ("Scenes");
    for (int i = 0; i < kNumScenes; ++i)
    {
        auto s = sc.getChild (i);
        scenes[i] = s.isValid() ? s.createCopy() : juce::ValueTree ("Scene");
        sceneNames[i] = s.isValid() ? s.getProperty ("name", juce::String::charToString ((juce::juce_wchar) ('A' + i))).toString()
                                    : juce::String::charToString ((juce::juce_wchar) ('A' + i));
    }
    if (scenes[activeScene].getNumChildren() > 0)
        recallScene (scenes[activeScene]);

    // node mappings come from the preset; global ones (scenes, tuner...) survive unless this is a full session
    std::vector<MidiMapping> next;
    if (! includeSession)
        for (auto& m : mappings)
            if (m.isGlobal()) next.push_back (m);
    for (auto mt : v.getChildWithName ("Midi"))
    {
        auto m = MidiMapping::fromState (mt);
        if (includeSession || ! m.isGlobal()) next.push_back (m);
    }
    mappings = next;

    if (includeSession)
    {
        auto s = v.getChildWithName ("Session");
        if (s.isValid())
        {
            inputMode = (int) s.getProperty ("inputMode", 0);
            inputGainDb = (float) s.getProperty ("inputGain", 0.0f);
            outputGainDb = (float) s.getProperty ("outputGain", 0.0f);
            limiterOn = (bool) s.getProperty ("limiter", true);
            inputPan = (float) s.getProperty ("inputPan", 0.0f);
            inputPhase = (bool) s.getProperty ("inputPhase", false);
            outputPan = (float) s.getProperty ("outputPan", 0.0f);
            outputWidth = (float) s.getProperty ("outputWidth", 100.0f);
            limiterCeilingDb = (float) s.getProperty ("ceiling", -0.3f);
            limiterReleaseMs = (float) s.getProperty ("limiterRelease", 60.0f);
            hearTrack (0, s.getProperty ("trackA").toString()); hearTrack (1, s.getProperty ("trackB").toString());
            duckDb = (float) s.getProperty ("duck", 0.0f);
            duckReleaseMs = (float) s.getProperty ("duckRelease", 180.0f);
            presetFile = juce::File (s.getProperty ("presetFile").toString());
            dirty = (bool) s.getProperty ("dirty", false);
        }
    }
    else
    {
        dirty = false;
    }

    if (onSceneChanged) onSceneChanged (activeScene);
    notifyGraphChanged();
    listeners.call ([] (Listener& l) { l.presetChanged(); l.sceneChanged(); l.midiMapChanged(); });
}

void Engine::loadDefaultRig() { loadFactory (0); }

const juce::StringArray& Engine::getFactoryNames()
{
    static const juce::StringArray names { initName, "Classic Rig", "Dual Amp Rig", "Bass Rig", "Bass Bi-Amp Rig",
                                           "Acoustic Rig", "Electric to Acoustic", "Vocal Rig", "Guitar + Vocal (2 inputs)", "Guitar + Bass (2 inputs)" };
    return names;
}

juce::String Engine::getFactoryDescription (int index)
{
    switch (index)
    {
        case 1:  return "gate, drive, amp, cab, chorus, delay, reverb";
        case 2:  return "the same, with two amps + cabs in parallel";
        case 3:  return "compressor, drive, fuzz, octave, SVT preamp, 8x10, chorus - all built in";
        case 4:  return "clean lows and driven highs on a crossover split";
        case 5:  return "for an acoustic's own pickup: preamp, compressor, chorus, delay, reverb";
        case 6:  return "your electric as an acoustic dreadnought, with room and chorus";
        case 7:  return "a microphone: vocal strip, pitch correction, harmony, delay, plate";
        case 8:  return "guitar on input 1 through an amp, a mic on input 2 through a vocal strip";
        case 9:  return "guitar on input 1, bass on input 2, each with its own amp and cab";
        default: return "gate, amp, cab";
    }
}

int Engine::getFactoryIndex() const
{
    if (presetFile != juce::File()) return -1;
    return getFactoryNames().indexOf (presetName);
}

juce::Array<juce::File> Engine::pickLibraryFiles (bool models, int count) const
{
    // what's loaded now comes first, so switching to a starting point keeps your amp and cab
    juce::Array<juce::File> out;
    // amps for the amp, cabinets for the cab (no pedal captures, rooms or experiments)
    auto suitable = [models] (const juce::File& f)
    {
        const auto g = classifyFile (f);
        return models ? (g == Gear::AmpHead || g == Gear::AmpCab || g == Gear::Unknown)
                      : (g == Gear::Cab || g == Gear::Unknown);
    };
    visitNodes (*root, [&] (Node& n)
    {
        juce::File f;
        if (auto* nb = dynamic_cast<NamBlock*> (&n)) { if (models) f = nb->getFile(); }
        else if (auto* ir = dynamic_cast<IrBlock*> (&n)) { if (! models) f = ir->getFile(); }
        if (f.existsAsFile() && suitable (f)) out.addIfNotAlreadyThere (f);
    });
    if (out.size() >= count) { out.resize (count); return out; }

    // then the first files (by name) in the folder of the first one, then in the library folders
    const auto pattern = models ? juce::String ("*.nam") : juce::String ("*.wav;*.aif;*.aiff;*.flac");
    auto addFrom = [&] (const juce::File& folder, bool recursive)
    {
        if (! folder.isDirectory() || out.size() >= count) return;
        auto found = folder.findChildFiles (juce::File::findFiles, recursive, pattern);
        std::sort (found.begin(), found.end(), [] (const juce::File& a, const juce::File& b)
        {
            return a.getFullPathName().compareNatural (b.getFullPathName()) < 0;
        });
        for (auto& f : found)
        {
            if (out.size() >= count) break;
            if (! isRandomExcluded (f) && suitable (f)) out.addIfNotAlreadyThere (f);
        }
    };
    if (! out.isEmpty()) addFrom (out[0].getParentDirectory(), false);
    const auto paths = getPaths (models ? "modelPaths" : "irPaths");
    for (int i = 0; i < paths.getNumPaths(); ++i) addFrom (paths.getRawString (i), true);
    return out;
}

std::unique_ptr<Chain> Engine::buildFactory (int index, juce::StringArray& sceneLabels)
{
    auto r = std::make_unique<Chain>();
    sceneLabels = { "A", "B", "C", "D" };
    juce::String err;

    // no IRs in the library yet: the built-in Cabinet stands in, so there's a speaker from the first note
    auto makeCab = [this] (bool haveIrs) -> std::unique_ptr<Node>
    {
        if (haveIrs) return std::make_unique<IrBlock>();
        return createNode (NodeType::Cab);
    };

    // no NAM captures in the library yet: the built-in amp stands in, so the first note sounds like a rig
    auto builtInAmp = [this] (const juce::String& guitarModel) -> std::unique_ptr<Node>
    {
        auto a = std::make_unique<AmpBlock>();
        const auto& ms = AmpBlock::models();
        const auto want = isBass() ? juce::String ("SVT") : guitarModel;
        for (int i = 0; i < (int) ms.size(); ++i)
            if (ms[(size_t) i].name.contains (want) || ms[(size_t) i].aka.contains (want)) { a->set (AmpBlock::pModel, (float) i); a->onChoiceChanged (AmpBlock::pModel); break; }
        return a;
    };

    if (index <= 0)
    {
        r->nodes.push_back (std::make_unique<GateBlock>());
        if (isBass()) r->nodes.push_back (builtInAmp ("SVT"));
        else
        {
            // the Tube Amp (a NAM block with no capture picked yet would play the guitar dry)
            auto a = std::make_unique<TubeAmpBlock>();
            const auto& ms = TubeAmpBlock::models();
            for (int i = 0; i < (int) ms.size(); ++i)
                if (ms[(size_t) i].name == "Brit 800") { a->set (TubeAmpBlock::pModel, (float) i); a->onChoiceChanged (TubeAmpBlock::pModel); }
            r->nodes.push_back (std::move (a));
        }
        r->nodes.push_back (makeCab (! pickLibraryFiles (false, 1).isEmpty()));
        return r;
    }

    // scenes for the rigs below: up to four blocks, switched on per scene
    auto scenes = [this, &sceneLabels] (juce::StringArray labels, std::array<Node*, 4> nodes, std::array<std::array<bool, 4>, 4> on)
    {
        sceneLabels = labels;
        std::array<juce::String, 4> ids;
        for (size_t k = 0; k < 4; ++k) ids[k] = nodes[k] != nullptr ? nodes[k]->id : juce::String();
        factoryScenes = { ids };
        factorySceneOn = on;
    };
    auto model = [] (Block& b, const char* name)
    {
        const auto& ms = fxModelsFor (b.getType());
        for (int i = 0; i < (int) ms.size(); ++i)
            if (ms[(size_t) i].name.contains (name) || ms[(size_t) i].aka.contains (name)) { b.set (b.getModelParam(), (float) i); b.applyModelStock(); return; }
    };
    auto plate = [] (float mix)
    {
        auto rv = std::make_unique<ReverbBlock>();
        rv->set (ReverbBlock::pType, 2.0f); rv->set (ReverbBlock::pDecay, 1.9f); rv->set (ReverbBlock::pMix, mix);
        return rv;
    };

    if (index == 5 || index == 6)
    {
        // an acoustic guitar (its pickup), or an electric made acoustic
        auto comp = std::make_unique<CompBlock>();
        comp->set (CompBlock::pThr, -24.0f); comp->set (CompBlock::pRatio, 3.0f); comp->set (CompBlock::pAtt, 15.0f);
        comp->set (CompBlock::pRel, 200.0f); comp->set (CompBlock::pMix, 100.0f);
        auto chorus = std::make_unique<ChorusBlock>();
        chorus->set (ChorusBlock::pRate, 0.5f); chorus->set (ChorusBlock::pDepth, 25.0f); chorus->set (ChorusBlock::pMix, 30.0f);
        auto delay = std::make_unique<DelayBlock>();
        delay->set (DelayBlock::pTime, 420.0f); delay->set (DelayBlock::pSync, 1.0f); delay->set (DelayBlock::pFeedback, 25.0f); delay->set (DelayBlock::pMix, 15.0f);
        delay->set (DelayBlock::pMode, 2.0f); delay->set (DelayBlock::pSpread, 80.0f);
        auto room = std::make_unique<ReverbBlock>();
        room->set (ReverbBlock::pType, 1.0f); room->set (ReverbBlock::pDecay, 2.2f); room->set (ReverbBlock::pMix, 22.0f);
        auto* chorusP = chorus.get(); auto* delayP = delay.get(); auto* roomP = room.get(); auto* compP = comp.get();
        if (index == 5)
        {
            auto pre = std::make_unique<AcousticPreBlock>();
            model (*pre, "Venue");
            r->nodes.push_back (std::move (pre));
        }
        else
        {
            auto body = std::make_unique<AcousticBodyBlock>();
            r->nodes.push_back (std::move (comp));
            r->nodes.push_back (std::move (body));
            comp.reset();
        }
        if (comp != nullptr) r->nodes.push_back (std::move (comp));
        r->nodes.push_back (std::move (chorus));
        r->nodes.push_back (std::move (delay));
        r->nodes.push_back (std::move (room));
        //                                         room   delay  chorus comp
        scenes ({ "Dry", "Room", "Ambient", "Chorus" }, { roomP, delayP, chorusP, compP },
                { { { false, false, false, true }, { true, false, false, true }, { true, true, false, true }, { true, false, true, true } } });
        return r;
    }

    // a microphone: the vocal chain (also one path of the guitar + vocal rig)
    struct VocalChain { Node* harmony; Node* tune; Node* delay; Node* verb; };
    auto vocalChain = [&] (Chain& c) -> VocalChain
    {
        auto strip = std::make_unique<VoiceStripBlock>();
        model (*strip, "1073");
        auto tune = std::make_unique<PitchCorrectBlock>();
        tune->set (PitchCorrectBlock::pSpeed, 35.0f); tune->set (PitchCorrectBlock::pHumanize, 35.0f);
        auto harmony = std::make_unique<HarmonizerBlock>();
        auto delay = std::make_unique<DelayBlock>();
        delay->set (DelayBlock::pTime, 110.0f); delay->set (DelayBlock::pSync, 1.0f); delay->set (DelayBlock::pFeedback, 10.0f); delay->set (DelayBlock::pMix, 12.0f);
        delay->set (DelayBlock::pHighCut, 4500.0f); delay->set (DelayBlock::pLowCut, 250.0f);
        auto verb = plate (20.0f);
        VocalChain v { harmony.get(), tune.get(), delay.get(), verb.get() };
        c.nodes.push_back (std::move (strip));
        c.nodes.push_back (std::move (tune));
        c.nodes.push_back (std::move (harmony));
        c.nodes.push_back (std::move (delay));
        c.nodes.push_back (std::move (verb));
        return v;
    };

    if (index == 7)
    {
        auto v = vocalChain (*r);
        //                                                 verb   harmony tune  slap
        scenes ({ "Dry", "Verb", "Harmony", "Tuned" }, { v.verb, v.harmony, v.tune, v.delay },
                { { { false, false, false, false }, { true, false, false, true }, { true, true, false, true }, { true, false, true, true } } });
        return r;
    }

    if (index == 8 || index == 9)
    {
        // two instruments at once: each path takes its own input of the audio interface
        auto split = std::make_unique<Split>();
        split->setMode (SplitMode::Parallel);
        split->autoGainSum = false;
        auto gtr = split->makeBranch();
        gtr->input = 1;   // Input 1
        gtr->level = 0.8f;
        auto gate = std::make_unique<GateBlock>();
        auto drive = std::make_unique<OverdriveBlock>();
        drive->set (OverdriveBlock::pDrive, 4.0f); drive->set (OverdriveBlock::pLevel, 2.0f);
        auto gtrDelay = std::make_unique<DelayBlock>();
        gtrDelay->set (DelayBlock::pTime, 380.0f); gtrDelay->set (DelayBlock::pSync, 1.0f); gtrDelay->set (DelayBlock::pFeedback, 28.0f); gtrDelay->set (DelayBlock::pMix, 18.0f);
        auto* driveP = drive.get(); auto* gtrDelayP = gtrDelay.get();
        gtr->chain->nodes.push_back (std::move (gate));
        gtr->chain->nodes.push_back (std::move (drive));
        gtr->chain->nodes.push_back (builtInAmp (index == 8 ? "Deluxe" : "JCM800"));
        auto gtrCab = std::make_unique<CabBlock>();
        if (index == 8) gtrCab->set (CabBlock::pCab, 0.0f);
        gtr->chain->nodes.push_back (std::move (gtrCab));
        gtr->chain->nodes.push_back (std::move (gtrDelay));

        auto other = split->makeBranch();
        other->input = 2;   // Input 2
        other->level = 0.8f;
        if (index == 8)
        {
            auto v = vocalChain (*other->chain);
            split->branches.push_back (std::move (gtr));
            split->branches.push_back (std::move (other));
            r->nodes.push_back (std::move (split));
            //                                                      drive   harmony  tune    gtr delay
            scenes ({ "Song", "Drive", "Harmony", "Tuned" }, { driveP, v.harmony, v.tune, gtrDelayP },
                    { { { false, false, false, true }, { true, false, false, true }, { false, true, false, true }, { false, false, true, true } } });
            return r;
        }
        auto comp = std::make_unique<CompBlock>();
        comp->set (CompBlock::pThr, -22.0f); comp->set (CompBlock::pRatio, 4.0f); comp->set (CompBlock::pAtt, 18.0f);
        comp->set (CompBlock::pRel, 180.0f); comp->set (CompBlock::pMix, 100.0f);
        auto grit = std::make_unique<BassDriveBlock>();
        grit->set (PedalBlock::pModel, 2.0f); grit->onChoiceChanged (PedalBlock::pModel);   // B7K
        auto* gritP = grit.get();
        auto bassAmp = std::make_unique<AmpBlock>();
        bassAmp->set (AmpBlock::pModel, (float) AmpBlock::firstBassModel()); bassAmp->onChoiceChanged (AmpBlock::pModel);
        auto bassCab = std::make_unique<CabBlock>();
        bassCab->set (CabBlock::pCab, (float) CabBlock::firstBassCab()); bassCab->set (CabBlock::pMic, 4.0f);
        other->chain->nodes.push_back (std::move (comp));
        other->chain->nodes.push_back (std::move (grit));
        other->chain->nodes.push_back (std::move (bassAmp));
        other->chain->nodes.push_back (std::move (bassCab));
        split->branches.push_back (std::move (gtr));
        split->branches.push_back (std::move (other));
        r->nodes.push_back (std::move (split));
        //                                                       gtr drive bass grit gtr delay
        scenes ({ "Clean", "Crunch", "Heavy", "Lead" }, { driveP, gritP, gtrDelayP, nullptr },
                { { { false, false, false, false }, { true, false, false, false }, { true, true, false, false }, { true, false, true, false } } });
        return r;
    }

    if (index == 3 || index == 4)
    {
        // the bass rigs are all built in: nothing to download before they make a sound
        auto comp = std::make_unique<CompBlock>();
        comp->set (CompBlock::pThr, -22.0f); comp->set (CompBlock::pRatio, 4.0f); comp->set (CompBlock::pAtt, 18.0f);
        comp->set (CompBlock::pRel, 180.0f); comp->set (CompBlock::pMix, 100.0f);
        auto grit = std::make_unique<BassDriveBlock>();
        grit->set (PedalBlock::pModel, 2.0f); grit->onChoiceChanged (PedalBlock::pModel);          // B7K
        auto fuzz = std::make_unique<BassDriveBlock>();
        fuzz->set (PedalBlock::pModel, 6.0f); fuzz->onChoiceChanged (PedalBlock::pModel);          // Bass Big Muff
        fuzz->set (PedalBlock::pVoice, 1.0f); fuzz->set (PedalBlock::pBlend, 25.0f);
        auto octave = std::make_unique<PitchBlock>();
        octave->set (PitchBlock::pMode, 0.0f); octave->set (PitchBlock::pMix, 40.0f); octave->set (PitchBlock::pTone, 2500.0f);
        auto pre = std::make_unique<AmpBlock>();                                                      // an SVT-CL
        pre->set (AmpBlock::pModel, (float) AmpBlock::firstBassModel()); pre->onChoiceChanged (AmpBlock::pModel);
        auto cab = std::make_unique<CabBlock>();
        cab->set (CabBlock::pCab, (float) CabBlock::firstBassCab()); cab->set (CabBlock::pMic, 4.0f);
        cab->set (CabBlock::pPosition, 35.0f); cab->set (CabBlock::pDistance, 15.0f);
        auto chorus = std::make_unique<ChorusBlock>();
        chorus->set (ChorusBlock::pRate, 0.5f); chorus->set (ChorusBlock::pDepth, 30.0f); chorus->set (ChorusBlock::pMix, 30.0f);

        auto* gritP = grit.get(); auto* fuzzP = fuzz.get(); auto* octaveP = octave.get(); auto* chorusP = chorus.get();
        r->nodes.push_back (std::move (comp));
        if (index == 3)
        {
            r->nodes.push_back (std::move (octave));
            r->nodes.push_back (std::move (grit));
            r->nodes.push_back (std::move (fuzz));
            r->nodes.push_back (std::move (pre));
            r->nodes.push_back (std::move (cab));
        }
        else
        {
            // bi-amp: everything under the crossover stays clean and centred, the grit lives above it
            auto split = std::make_unique<Split>();
            auto lows = split->makeBranch();
            auto lowComp = std::make_unique<LimiterBlock>();
            lows->chain->nodes.push_back (std::move (lowComp));
            auto highs = split->makeBranch();
            grit->set (PedalBlock::pBlend, 0.0f); fuzz->set (PedalBlock::pBlend, 0.0f);
            highs->chain->nodes.push_back (std::move (octave));
            highs->chain->nodes.push_back (std::move (grit));
            highs->chain->nodes.push_back (std::move (fuzz));
            highs->chain->nodes.push_back (std::move (cab));
            split->branches.push_back (std::move (lows));
            split->branches.push_back (std::move (highs));
            split->setMode (SplitMode::Crossover);
            split->xoverLow = 180.0f;
            r->nodes.push_back (std::move (split));
            r->nodes.push_back (std::move (pre));
        }
        r->nodes.push_back (std::move (chorus));

        sceneLabels = { "Clean", "Grit", "Fuzz", "Chorus" };
        factoryScenes = { { gritP->id, fuzzP->id, octaveP->id, chorusP->id } };
        //                    grit   fuzz   octave chorus
        factorySceneOn = { { { false, false, false, false },
                             { true,  false, false, false },
                             { false, true,  true,  false },
                             { false, false, false, true  } } };
        return r;
    }

    const int amps = index == 2 ? 2 : 1;
    const auto models = pickLibraryFiles (true, amps);
    const auto irFiles = pickLibraryFiles (false, amps);

    auto ampAndCab = [&] (Chain& c, int which)
    {
        if (models.isEmpty())
            c.nodes.push_back (builtInAmp (which == 0 ? "JCM800" : "AC30"));
        else
        {
            auto nam = std::make_unique<NamBlock>();
            // the second amp falls back to the first model (or IR) if the library only has one
            loadGear (*nam, models[juce::jmin (which, models.size() - 1)], err);
            c.nodes.push_back (std::move (nam));
        }
        auto cab = makeCab (! irFiles.isEmpty());
        if (auto* ir = dynamic_cast<IrBlock*> (cab.get())) loadGear (*ir, irFiles[juce::jmin (which, irFiles.size() - 1)], err);
        else if (auto* cb = dynamic_cast<CabBlock*> (cab.get()); cb != nullptr && which == 1 && ! isBass()) cb->set (CabBlock::pCab, 5.0f);   // a Greenback beside the V30
        c.nodes.push_back (std::move (cab));
    };

    // the classic order: gate -> drive -> amp -> cab -> modulation -> delay -> reverb
    auto gate = std::make_unique<GateBlock>();
    auto drive = std::make_unique<OverdriveBlock>();
    drive->set (OverdriveBlock::pDrive, 3.5f);
    drive->set (OverdriveBlock::pTone, 5.5f);
    drive->set (OverdriveBlock::pLevel, 2.0f);
    auto chorus = std::make_unique<ChorusBlock>();
    chorus->set (ChorusBlock::pRate, 0.6f);
    chorus->set (ChorusBlock::pDepth, 35.0f);
    chorus->set (ChorusBlock::pMix, 35.0f);
    auto delay = std::make_unique<DelayBlock>();
    delay->set (DelayBlock::pTime, 380.0f); delay->set (DelayBlock::pSync, 1.0f);
    delay->set (DelayBlock::pFeedback, 28.0f);
    delay->set (DelayBlock::pMix, 18.0f);
    delay->set (DelayBlock::pHighCut, 5500.0f);
    auto reverb = std::make_unique<ReverbBlock>();
    reverb->set (ReverbBlock::pType, 2.0f);   // plate
    reverb->set (ReverbBlock::pDecay, 1.8f);
    reverb->set (ReverbBlock::pMix, 18.0f);

    auto* driveP = drive.get();
    auto* chorusP = chorus.get();
    auto* delayP = delay.get();
    auto* reverbP = reverb.get();

    r->nodes.push_back (std::move (gate));
    r->nodes.push_back (std::move (drive));
    if (amps == 1)
        ampAndCab (*r, 0);
    else
    {
        auto split = std::make_unique<Split>();
        for (int i = 0; i < 2; ++i)
        {
            auto b = split->makeBranch();
            ampAndCab (*b->chain, i);
            b->pan = i == 0 ? -0.4f : 0.4f;   // a little width between the two amps
            split->branches.push_back (std::move (b));
        }
        split->setMode (SplitMode::Parallel);
        split->autoGainSum = true;
        r->nodes.push_back (std::move (split));
    }
    r->nodes.push_back (std::move (chorus));
    r->nodes.push_back (std::move (delay));
    r->nodes.push_back (std::move (reverb));

    // scenes: clean, crunch, lead, dry (bypass states; set up by loadFactory)
    sceneLabels = { "Clean", "Crunch", "Lead", "Dry" };
    factoryScenes =
    {
        //  drive  chorus delay  reverb  (true = on)
        { driveP->id, chorusP->id, delayP->id, reverbP->id },
    };
    //                    drive  chorus delay  reverb
    factorySceneOn = { { { false, true,  true,  true  },    // Clean: chorus, delay, reverb
                         { true,  false, false, true  },    // Crunch: drive, reverb
                         { true,  false, true,  true  },    // Lead: drive, delay, reverb
                         { false, false, false, false } } }; // Dry: just the amp
    return r;
}

int Engine::getNumStyles() { return (int) stylePresets().size(); }
juce::String Engine::getStyleName (int i)        { return juce::isPositiveAndBelow (i, getNumStyles()) ? juce::String (stylePresets()[(size_t) i].name) : juce::String(); }
juce::String Engine::getStyleCategory (int i)    { return juce::isPositiveAndBelow (i, getNumStyles()) ? juce::String (stylePresets()[(size_t) i].category) : juce::String(); }
juce::String Engine::getStyleDescription (int i) { return juce::isPositiveAndBelow (i, getNumStyles()) ? juce::String (stylePresets()[(size_t) i].blurb) : juce::String(); }
juce::StringArray Engine::getStyleCategories()   { return styleCategories(); }

int Engine::getStyleIndex() const
{
    if (presetFile != juce::File()) return -1;
    for (int i = 0; i < getNumStyles(); ++i)
        if (presetName == stylePresets()[(size_t) i].name) return i;
    return -1;
}

void Engine::loadStyle (int index)
{
    if (dirty) checkpoint();
    index = juce::jlimit (0, getNumStyles() - 1, index);
    const auto& st = stylePresets()[(size_t) index];
    setBass (st.bassRig);

    factoryScenes.clear();
    StyleParts parts;
    auto r = buildStyle (st, parts);
    r->prepare (sampleRate, blockSize);
    {
        const juce::ScopedLock sl (lock);
        std::swap (root, r);
    }
    if (r != nullptr) announceDeletion (*r);
    r.reset();

    presetName = st.name;
    presetFile = juce::File();

    // Rhythm, Lead, Clean, Dry: built last to first, so Rhythm is left live
    const juce::String labels[kNumScenes] { "Rhythm", "Lead", "Clean", "Dry" };
    auto on = [] (Node* n, bool b) { if (n != nullptr) n->bypassed = ! b; };
    for (int sc = kNumScenes - 1; sc >= 0; --sc)
    {
        sceneNames[sc] = labels[sc];
        for (auto* d : parts.drives) on (d, sc != 2);
        for (auto* k : parts.keep) on (k, true);
        on (parts.leadBoost, sc == 1);
        on (parts.leadLevel, sc == 1);
        on (parts.mod, sc == 2 || (sc == 0 && parts.modInRhythm));
        on (parts.delay, sc != 3);
        on (parts.reverb, sc != 3);
        scenes[sc] = captureScene();
    }

    activeScene = 0;
    mappings.erase (std::remove_if (mappings.begin(), mappings.end(), [] (const MidiMapping& m) { return ! m.isGlobal(); }), mappings.end());
    dirty = false;
    notifyGraphChanged();
    listeners.call ([] (Listener& l) { l.presetChanged(); l.sceneChanged(); });
}

void Engine::loadFactory (int index)
{
    if (dirty) checkpoint();
    index = juce::jlimit (0, getFactoryNames().size() - 1, index);
    if (index == 3 || index == 4) setBass (true);   // a bass rig: the tuner and the dice follow
    else if (index >= 5) setBass (false);

    factoryScenes.clear();
    juce::StringArray labels;
    auto r = buildFactory (index, labels);
    r->prepare (sampleRate, blockSize);
    {
        const juce::ScopedLock sl (lock);
        std::swap (root, r);
    }
    if (r != nullptr) announceDeletion (*r);
    r.reset();

    presetName = getFactoryNames()[index];
    presetFile = juce::File();
    for (int i = 0; i < kNumScenes; ++i) sceneNames[i] = labels[i];

    if (! factoryScenes.empty())
    {
        const auto& ids = factoryScenes[0];
        const auto& on = factorySceneOn;
        for (int sc = kNumScenes - 1; sc >= 0; --sc)
        {
            for (int k = 0; k < 4; ++k)
                if (auto* n = findNode (ids[(size_t) k])) n->bypassed = ! on[sc][k];
            scenes[sc] = captureScene();
        }
        // leaves scene A (Clean) live
    }
    else
        for (auto& s : scenes) s = captureScene();

    activeScene = 0;
    mappings.erase (std::remove_if (mappings.begin(), mappings.end(), [] (const MidiMapping& m) { return ! m.isGlobal(); }), mappings.end());
    dirty = false;
    notifyGraphChanged();
    listeners.call ([] (Listener& l) { l.presetChanged(); l.sceneChanged(); });

    if (index > 0)
    {
        int missing = 0;
        visitNodes (*root, [&] (Node& n)
        {
            if (auto* nb = dynamic_cast<NamBlock*> (&n)) missing += nb->getFile().existsAsFile() ? 0 : 1;
        });
        if (missing > 0)
            message ("No .nam models found yet: add your model folder in Settings, or drop a model on the amp");
    }
}

//==============================================================================
juce::File Engine::getPresetFolder() const
{
    // Synsmith keeps its patches in a folder of their own, beside the rigs (Synsmith's folder, from before
    // the rename, is taken over)
    if (keys)
    {
        auto f = getFolder ("presetFolder").getChildFile ("Synsmith");
        if (const auto old = getFolder ("presetFolder").getChildFile ("Synsmith"); ! f.isDirectory() && old.isDirectory()) old.moveFileTo (f);
        f.createDirectory();
        return f;
    }
    return getFolder ("presetFolder");
}

juce::Array<juce::File> Engine::getPresetFiles() const
{
    auto files = getPresetFolder().findChildFiles (juce::File::findFiles, true, "*.rig");
    if (! keys) files.removeIf ([this] (const juce::File& f) { return f.isAChildOf (getPresetFolder().getChildFile ("Synsmith")) || f.isAChildOf (getPresetFolder().getChildFile ("Synsmith")); });
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFileName().compareNatural (b.getFileName()) < 0;
    });
    return files;
}

bool Engine::loadPreset (const juce::File& f)
{
    if (dirty) checkpoint();   // unsaved changes can be got back with undo
    auto xml = juce::parseXML (f);
    if (xml == nullptr)
    {
        message ("Couldn't read preset " + f.getFileName());
        return false;
    }
    setState (juce::ValueTree::fromXml (*xml), false);
    presetFile = f;
    presetName = f.getFileNameWithoutExtension();
    dirty = false;
    listeners.call ([] (Listener& l) { l.presetChanged(); });
    return true;
}

bool Engine::savePreset (const juce::File& f)
{
    presetName = f.getFileNameWithoutExtension();
    storeScene();
    auto state = getState (false);
    if (auto xml = state.createXml())
    {
        f.getParentDirectory().createDirectory();
        if (xml->writeTo (f))
        {
            presetFile = f;
            dirty = false;
            listeners.call ([] (Listener& l) { l.presetChanged(); });
            message ("Saved " + f.getFileName());
            return true;
        }
    }
    message ("Couldn't save " + f.getFullPathName());
    return false;
}

void Engine::stepPreset (int delta)
{
    // Init and the starting points first, then the saved presets
    auto files = getPresetFiles();
    if (keys)
    {
        const int nk = getKeysPatchNames().size(), count = nk + files.size();
        int cur = files.indexOf (presetFile);
        if (cur >= 0) cur += nk;
        else cur = juce::jmax (0, getKeysPatchNames().indexOf (presetName));
        const int next = ((cur + delta) % count + count) % count;
        if (next < nk) loadKeysPatch (next);
        else loadPreset (files[next - nk]);
        return;
    }
    const int nf = getFactoryNames().size(), ns = getNumStyles();
    const int count = files.size() + nf + ns;
    int cur = files.indexOf (presetFile);
    if (cur >= 0) cur += nf + ns;
    else if (getStyleIndex() >= 0) cur = nf + getStyleIndex();
    else cur = juce::jmax (0, getFactoryIndex());   // an unsaved rig counts as Init
    const int next = ((cur + delta) % count + count) % count;
    if (next < nf) loadFactory (next);
    else if (next < nf + ns) loadStyle (next - nf);
    else loadPreset (files[next - nf - ns]);
}

//==============================================================================
juce::ValueTree Engine::snapshot() const
{
    auto v = getState (false);
    v.setProperty ("undoFile", presetFile.getFullPathName(), nullptr);
    v.setProperty ("undoDirty", dirty, nullptr);
    return v;
}

void Engine::restore (const juce::ValueTree& v)
{
    setState (v, false);
    presetFile = juce::File (v.getProperty ("undoFile").toString());
    dirty = (bool) v.getProperty ("undoDirty", true);
    listeners.call ([] (Listener& l) { l.presetChanged(); });
}

void Engine::checkpoint()
{
    if (undoSuppress > 0) return;
    undoStack.push_back (snapshot());
    if (undoStack.size() > 40) undoStack.erase (undoStack.begin());
    redoStack.clear();
}

bool Engine::undo()
{
    if (undoStack.empty()) return false;
    redoStack.push_back (snapshot());
    auto v = undoStack.back();
    undoStack.pop_back();
    restore (v);
    return true;
}

bool Engine::redo()
{
    if (redoStack.empty()) return false;
    undoStack.push_back (snapshot());
    auto v = redoStack.back();
    redoStack.pop_back();
    restore (v);
    return true;
}

//==============================================================================
juce::File Engine::getBlockPresetFolder (const Node& n) const
{
    juce::String key;
    if (auto* pb = dynamic_cast<const PluginBlock*> (&n)) key = "VST - " + pb->getDescription().name;
    else if (n.getType() == NodeType::Nam) key = "NAM Amp";
    else if (n.getType() == NodeType::Ir) key = "Cab IR";
    else key = n.getName();
    return getBlockPresetRoot().getChildFile (juce::File::createLegalFileName (key));
}

juce::Array<juce::File> Engine::getBlockPresets (const Node& n) const
{
    auto files = getBlockPresetFolder (n).findChildFiles (juce::File::findFiles, false, "*.rbp");
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    return files;
}

bool Engine::saveBlockPreset (const Node& n, const juce::String& name)
{
    auto v = n.toState().createCopy();
    for (auto* prop : { "id", "bypass", "autoGain", "autoGainDb", "locked" }) v.removeProperty (prop, nullptr);
    v.setProperty ("presetName", name, nullptr);
    const auto f = getBlockPresetFolder (n).getChildFile (juce::File::createLegalFileName (name) + ".rbp");
    f.getParentDirectory().createDirectory();
    if (auto xml = v.createXml(); xml != nullptr && xml->writeTo (f))
    {
        message ("Saved block preset " + name);
        return true;
    }
    message ("Couldn't save " + f.getFullPathName());
    return false;
}

Node* Engine::loadBlockPreset (const juce::String& id, const juce::File& f)
{
    auto* current = findNode (id);
    auto xml = juce::parseXML (f);
    if (current == nullptr || xml == nullptr) return nullptr;
    auto v = juce::ValueTree::fromXml (*xml);
    if (nodeTypeFromString (v["type"].toString()) != current->getType()) { message ("That preset is for a different block"); return nullptr; }
    auto n = buildNode (v);
    if (n == nullptr) return nullptr;
    auto* r = replace (id, std::move (n), true);
    if (r != nullptr) message ("Loaded " + f.getFileNameWithoutExtension());
    return r;
}

void applyFactoryPreset (Block& blk, const FactoryPreset& p)
{
    auto* b = &blk;
    const bool nam = b->getType() == NodeType::Nam;
    for (int i = 0; i < b->numParams(); ++i)
    {
        const auto& sid = b->getSpecs()[(size_t) i].id;
        // what's loaded and the level trims stay as they are
        if (sid == "capture" || sid == "normalize" || (nam && (sid == "input" || sid == "output"))) continue;
        b->set (i, b->getSpecs()[(size_t) i].def);
    }
    // a preset that picks a model starts from that model's own settings, then sets its knobs
    for (auto& [pid, v] : p.values)
        if (pid == "model")
            if (const int i = b->indexOf (pid); i >= 0) { b->set (i, v); b->onChoiceChanged (i); }
    for (auto& [pid, v] : p.values)
        if (const int i = b->indexOf (pid); i >= 0 && pid != "model") b->set (i, v);
    b->calibrated.store (true);
}

bool Engine::applyFactoryPreset (const juce::String& id, int index)
{
    auto* b = dynamic_cast<Block*> (findNode (id));
    if (b == nullptr || dynamic_cast<PluginBlock*> (b) != nullptr) return false;
    const auto& presets = factoryPresets (b->getType());
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return false;
    const auto& p = presets[(size_t) index];
    checkpoint();
    rig::applyFactoryPreset (*b, p);
    b->presetName = p.name;
    b->calibrated.store (true);
    markDirty();
    message (b->getName() + ": " + p.name);
    return true;
}

Node* Engine::initBlock (const juce::String& id)
{
    auto* current = findNode (id);
    if (current == nullptr) return nullptr;
    if (auto* pb = dynamic_cast<PluginBlock*> (current))
    {
        checkpoint();
        pb->resetToDefaults();
        for (int i = 0; i < pb->numParams(); ++i) pb->set (i, pb->getSpecs()[(size_t) i].def);
        markDirty();
        return pb;
    }
    auto v = current->toState().createCopy();
    if (auto* b = dynamic_cast<Block*> (current))
        for (auto& sp : b->getSpecs())
            v.setProperty ("p_" + sp.id, sp.def, nullptr);
    auto n = buildNode (v);
    return n != nullptr ? replace (id, std::move (n), true) : nullptr;
}

} // namespace rig
