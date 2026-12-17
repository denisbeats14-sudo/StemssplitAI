#include <JuceHeader.h>
#include <atomic>
#include <thread>
using namespace juce;
class Editor;
class Processor final : public AudioProcessor {
public:
 Processor(): AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)) { formats.registerBasicFormats(); }
 ~Processor() override { if(worker.joinable()) worker.join(); }
 AudioFormatManager formats;
 std::atomic<bool> busy{false};
 CriticalSection lock;
 String status="ARRASTRA UNA CANCION";
 File input, output, python;
 std::thread worker;
 void setStatus(String s){ const ScopedLock l(lock); status=std::move(s); }
 String getStatus(){const ScopedLock l(lock);return status;}
 void start(bool two){
  if(busy.load() || !input.existsAsFile() || !python.existsAsFile() || !output.isDirectory()) return;
  if(worker.joinable()) worker.join();
  const auto src=input, exe=python;
  const auto dst=output.getNonexistentChildFile("StemSplit-"+src.getFileNameWithoutExtension(),"",false);
  if(!dst.createDirectory().wasOk()){setStatus("ERROR AL CREAR CARPETA");return;}
  busy=true; setStatus("SEPARANDO...");
  worker=std::thread([this,src,dst,exe,two]{
   StringArray args{exe.getFullPathName(),"-m","demucs","-n","htdemucs","--float32","-o",dst.getFullPathName()};
   if(two) { args.add("--two-stems"); args.add("vocals"); }
   args.add(src.getFullPathName());
   ChildProcess process;
   if(!process.start(args, ChildProcess::wantStdOut|ChildProcess::wantStdErr)){setStatus("NO SE PUDO INICIAR EL MOTOR");busy=false;return;}
   auto log=process.readAllProcessOutput(); process.waitForProcessToFinish(-1);
   dst.getChildFile("stemsplit-log.txt").replaceWithText(log);
   auto folder=dst.getChildFile("htdemucs").getChildFile(src.getFileNameWithoutExtension());
   bool ok=process.getExitCode()==0 && folder.getChildFile("vocals.wav").existsAsFile();
   if(two) ok=ok && folder.getChildFile("no_vocals.wav").existsAsFile();
   else for(auto name:{"drums.wav","bass.wav","other.wav"}) ok=ok && folder.getChildFile(name).existsAsFile();
   setStatus(ok?"LISTO - ABRIR WAV":"ERROR - REVISA EL REGISTRO");busy=false;
  });
 }
 const String getName() const override{return "StemSplitAI";}
 void prepareToPlay(double,int) override{} void releaseResources() override{}
 bool isBusesLayoutSupported(const BusesLayout& l) const override {return l.getMainInputChannelSet()==l.getMainOutputChannelSet() && (l.getMainOutputChannelSet()==AudioChannelSet::mono()||l.getMainOutputChannelSet()==AudioChannelSet::stereo());}
 void processBlock(AudioBuffer<float>&,MidiBuffer&) override{} // pass through; offline separation in worker
 double getTailLengthSeconds() const override{return 0;}
 bool acceptsMidi() const override{return false;} bool producesMidi() const override{return false;} bool isMidiEffect() const override{return false;}
 int getNumPrograms() override{return 1;} int getCurrentProgram() override{return 0;} void setCurrentProgram(int) override{} const String getProgramName(int) override{return {};} void changeProgramName(int,const String&) override{}
 bool hasEditor() const override{return true;} AudioProcessorEditor* createEditor() override;
 void getStateInformation(MemoryBlock& b) override{MemoryOutputStream s(b,true);s.writeString(python.getFullPathName());s.writeString(output.getFullPathName());}
 void setStateInformation(const void* d,int n) override{MemoryInputStream s(d,(size_t)n,false);python=File(s.readString());output=File(s.readString());}
};
class Editor final : public AudioProcessorEditor, public FileDragAndDropTarget, private Timer {
 Processor& p; TextButton load{"CARGAR AUDIO"}, all{"SEPARAR TODO"}, two{"VOZ / INSTRUMENTAL"}, engine{"MOTOR"}, folder{"CARPETA"}, reveal{"ABRIR WAV"};
 std::unique_ptr<FileChooser> chooser; AudioThumbnailCache cache{4}; AudioThumbnail thumb{512,p.formats,cache};
 void choose(int kind){
  if(p.busy) return;
  chooser=std::make_unique<FileChooser>(kind==0?"Select audio":kind==1?"Select Python executable":"Select output directory",File{},kind==0?"*.wav;*.mp3;*.flac;*.aiff;*.aif;*.m4a":"*");
  auto flags=FileBrowserComponent::openMode | (kind==2?FileBrowserComponent::canSelectDirectories:FileBrowserComponent::canSelectFiles);
  chooser->launchAsync(flags,[safe=Component::SafePointer<Editor>(this),kind](const FileChooser& c){if(!safe)return;auto f=c.getResult();if(kind==0&&f.existsAsFile())safe->select(f);if(kind==1&&f.existsAsFile())safe->p.python=f;if(kind==2&&f.isDirectory())safe->p.output=f;});
 }
 void select(File f){if(p.busy)return;p.input=f;thumb.setSource(new FileInputSource(f));p.setStatus("LISTO PARA SEPARAR");repaint();}
 void timerCallback() override{bool ready=!p.busy && p.input.existsAsFile()&&p.python.existsAsFile()&&p.output.isDirectory();all.setEnabled(ready);two.setEnabled(ready);load.setEnabled(!p.busy);engine.setEnabled(!p.busy);folder.setEnabled(!p.busy);repaint();}
public:
 Editor(Processor& proc):AudioProcessorEditor(proc),p(proc){setSize(420,480);for(auto* b:{&load,&all,&two,&engine,&folder,&reveal}){addAndMakeVisible(b);b->setColour(TextButton::buttonColourId,Colour(0xffdeddd0));b->setColour(TextButton::textColourOffId,Colour(0xff203539));}all.setColour(TextButton::buttonColourId,Colour(0xffe95140));all.setColour(TextButton::textColourOffId,Colours::white);load.onClick=[this]{choose(0);};engine.onClick=[this]{choose(1);};folder.onClick=[this]{choose(2);};all.onClick=[this]{p.start(false);};two.onClick=[this]{p.start(true);};reveal.onClick=[this]{if(p.output.isDirectory())p.output.startAsProcess();};if(p.input.existsAsFile())thumb.setSource(new FileInputSource(p.input));startTimerHz(12);}
 void resized() override{load.setBounds(26,246,368,34);all.setBounds(26,296,180,76);two.setBounds(214,296,180,76);engine.setBounds(26,390,116,32);folder.setBounds(152,390,116,32);reveal.setBounds(278,390,116,32);}
 void paint(Graphics& g) override{
  g.fillAll(Colour(0xff18383b));g.setColour(Colour(0xffe8e4d7));g.fillRoundedRectangle(12,12,396,456,20);g.setColour(Colour(0xff252d2e));g.fillRoundedRectangle(26,52,368,170,12);g.setColour(Colour(0xff23383a));g.setFont(22);g.drawText("StemSplit AI",28,20,300,29,Justification::centredLeft);g.setColour(Colour(0xffa4c9ae));g.setFont(12);g.drawFittedText(p.getStatus(),38,63,344,20,Justification::centredLeft,1);g.setColour(Colour(0xffc9c7b7));if(thumb.getTotalLength()>0)thumb.drawChannels(g,{38,90,344,88},0,thumb.getTotalLength(),0.9f);else g.drawHorizontalLine(134,38,382);g.drawFittedText(p.input.existsAsFile()?p.input.getFileName():"ARRASTRA UNA CANCION",38,185,344,24,Justification::centred,1);g.setColour(Colour(0xff77817b));for(int y=230;y<240;y+=4)for(int x=30;x<390;x+=5)g.fillEllipse((float)x,(float)y,1.8f,1.8f);g.setFont(11);g.drawFittedText((p.python.existsAsFile()?String("MOTOR LISTO"):String("CONFIGURAR MOTOR"))+"  /  "+(p.output.isDirectory()?String("CARPETA LISTA"):String("ELEGIR CARPETA")),26,432,368,20,Justification::centred,1);
 }
 bool isInterestedInFileDrag(const StringArray& f) override{return !p.busy && f.size()==1;}
 void filesDropped(const StringArray& f,int,int) override{if(f.size()==1)select(File(f[0]));}
};
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);} AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor();}
