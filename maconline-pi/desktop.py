"""Tk front end. Only the Tk thread reads or updates widgets."""
if __name__ == '__main__':
    from maconline_pi import main
    raise SystemExit(main(default_gui=True))

import queue
from pathlib import Path
from threading import Event, Thread
import tkinter as tk
from tkinter import ttk, filedialog, messagebox
from tkinter.font import nametofont

from bridge import Bridge, Settings, RATES, adapters
from installer import ensure_tcpser, find_tcpser
from receiver import FORMATS, receive_file
from sender import prepare, serial_port, transmit

INK, MUTED, BLUE, PAPER = '#192c46', '#53657a', '#164fa7', '#eef2f7'


class Desktop:
    def __init__(self, root):
        self.root = root
        root.title('MacOnline! Companion')
        root.configure(bg=PAPER)
        root.resizable(True, True)
        root.columnconfigure(0, weight=1)
        root.rowconfigure(3, weight=1)
        self.events = queue.Queue()
        self.cancel = Event()
        self.busy = None
        self.data = None
        self.last_state = None
        try:
            cfg = Settings.load()
        except ValueError as exc:
            cfg = Settings()
            messagebox.showwarning('Check your settings', str(exc), parent=root)
        self.bridge = Bridge(find_tcpser(), cfg)
        self.device = tk.StringVar(value=cfg.device)
        self.baud = tk.StringVar(value=cfg.baud)
        self.port = tk.StringVar(value=cfg.port)
        self.status = tk.StringVar()
        self.engine = tk.StringVar()
        self.result = tk.StringVar(value='Ready. Choose your serial adapter to begin.')
        self.file_info = tk.StringVar(value='No file selected')
        self.style()
        header = tk.Frame(root, bg=INK, padx=22, pady=14)
        header.grid(row=0, column=0, sticky='ew')
        tk.Label(header, text='MacOnline!', font=self.title_font, fg='white', bg=INK).pack(side='left')
        tk.Label(header, text='COMPANION', fg='#b2cff6', bg=INK, padx=12).pack(side='left')
        tk.Label(header, textvariable=self.status, fg='#ffffff', bg=INK).pack(side='right')

        card = ttk.Frame(root, padding=(16,12))
        card.grid(row=1, column=0, sticky='ew', padx=18, pady=(16,10))
        card.columnconfigure(0,weight=1)
        for i, name in enumerate(['Serial adapter', '', 'Baud rate', 'Local port']):
            ttk.Label(card, text=name).grid(row=0,column=i,sticky='w',padx=4,pady=(0,5))
        self.devices = ttk.Combobox(card, textvariable=self.device, width=30)
        self.refresh = ttk.Button(card, text='Refresh', command=self.scan)
        self.rates = ttk.Combobox(card, textvariable=self.baud, values=RATES, width=8, state='readonly')
        self.listener = ttk.Entry(card, textvariable=self.port, width=8)
        self.save = ttk.Button(card, text='Save settings', command=self.save_config)
        self.inputs = [self.devices,self.refresh,self.rates,self.listener,self.save]
        for col, widget in enumerate(self.inputs):
            widget.grid(row=1,column=col,padx=4,sticky='ew')
        ttk.Label(card,text='8-N-1   /   No flow control   /   Local listener only',style='Muted.TLabel').grid(
            row=2,column=0,columnspan=5,sticky='w',padx=4,pady=(10,0))

        tabs = ttk.Notebook(root)
        self.tabs = tabs
        tabs.grid(row=3,column=0,padx=18,sticky='nsew')
        modem, files, incoming, logs = [ttk.Frame(tabs, padding=18) for _ in range(4)]
        for frame, title in [(modem,'Modem bridge'),(files,'Send file'),(incoming,'Receive file'),(logs,'Diagnostics')]:
            tabs.add(frame,text=title)
        self.heading(modem,'Serial modem')
        ttk.Label(modem,textvariable=self.engine,style='Muted.TLabel',wraplength=580).pack(anchor='w',pady=(4,14))
        tools = ttk.Frame(modem)
        tools.pack(anchor='w')
        self.start = self.button(tools,'Start bridge',self.start_bridge,True)
        self.stop = self.button(tools,'Stop',lambda:self.job('Stopping',self.stop_bridge))
        self.restart = self.button(tools,'Restart',lambda:self.job('Restarting',self.restart_bridge))
        self.install = self.button(tools,'Install tcpser',lambda:self.job('Installing',self.install_bridge))
        ttk.Separator(modem).pack(fill='x',pady=15)
        ttk.Label(modem,text='On your classic Macintosh',font=self.bold).pack(anchor='w')
        ttk.Label(modem, text='Match the baud rate in File > Settings. Select 8-N-1 and turn off XON/XOFF.\nStart the bridge here, then type AT and press Return on the Mac. Look for OK.\nHang up on the Mac before stopping or restarting the bridge.',
                  justify='left',wraplength=610).pack(anchor='w',pady=6)

        self.heading(files,'Send to MacOnline! 1.1')
        ttk.Label(files,text='Stop the bridge first. Text or MacBinary, up to 350 KiB.',style='Muted.TLabel').pack(anchor='w',pady=(2,10))
        controls = ttk.Frame(files)
        controls.pack(anchor='w')
        self.pick = self.button(controls,'Choose file…',self.choose)
        self.send = self.button(controls,'Send file',self.send_file,True)
        self.abort = self.button(controls,'Cancel transfer',self.cancel.set)
        ttk.Label(files,textvariable=self.file_info,wraplength=590).pack(anchor='w',pady=10)
        self.bar = ttk.Progressbar(files, maximum=100)
        self.bar.pack(fill='x')
        ttk.Label(files,text='After clicking Send file, choose File > Receive File on your Mac within 90 seconds.\nEnter the byte count shown above, choose a new name and save.',wraplength=600).pack(anchor='w',pady=10)

        self.heading(incoming,'Receive from the classic Macintosh')
        ttk.Label(incoming,text='Stop the bridge. On the Mac, choose File > Send File and open a document.',
                  style='Muted.TLabel',wraplength=600).pack(anchor='w',pady=(3,10))
        self.format = ttk.Combobox(incoming,state='readonly',values=list(FORMATS.values()),width=32)
        self.format.current(0)
        self.format.pack(anchor='w')
        ttk.Label(incoming,text='Archive keeps both forks. Data and text save only the data fork.',wraplength=590).pack(anchor='w',pady=7)
        row = ttk.Frame(incoming)
        row.pack(anchor='w')
        self.receive = self.button(row,'Receive as…',self.receive_as,True)
        self.abort_receive = self.button(row,'Cancel transfer',self.cancel.set)
        self.in_bar = ttk.Progressbar(incoming,maximum=100)
        self.in_bar.pack(fill='x',pady=(14,0))

        ttk.Button(logs,text='Refresh diagnostics',command=self.diagnostics).pack(anchor='w')
        self.log = tk.Text(logs, height=9, width=58, bg=PAPER, fg=INK, relief='flat', padx=10, pady=10, wrap='word',state='disabled')
        self.log.pack(fill='both',expand=True,pady=(10,0))
        tabs.bind('<<NotebookTabChanged>>', lambda e: self.diagnostics() if tabs.index('current')==3 else None)
        ttk.Label(root,textvariable=self.result,style='Status.TLabel',wraplength=620).grid(row=4,column=0,sticky='ew',padx=20,pady=12)
        self.scan()
        self.sync()
        root.update_idletasks()
        root.minsize(root.winfo_reqwidth(),root.winfo_reqheight())
        root.protocol('WM_DELETE_WINDOW',self.close)
        self.poll_id=root.after(100,self.poll)

    def style(self):
        style = ttk.Style(self.root)
        style.theme_use('clam')
        family = nametofont('TkDefaultFont').actual('family')
        self.title_font = (family,19,'bold')
        self.bold = (family,11,'bold')
        style.configure('.',background='white', foreground=INK)
        style.configure('Muted.TLabel',foreground=MUTED)
        style.configure('Status.TLabel',background=PAPER,foreground=INK)
        style.configure('TButton',padding=(10,7),background=PAPER,bordercolor='#c6d0df')
        style.map('TButton',background=[('active','#dee9f8')])
        style.configure('Primary.TButton',background=BLUE,foreground='white',bordercolor=BLUE)
        style.map('Primary.TButton',background=[('disabled','#d8dfe9'),('active','#103e85')],foreground=[('disabled',MUTED)])
        style.configure('TNotebook',background=PAPER,borderwidth=0)
        style.configure('TNotebook.Tab',padding=(15,8))
        style.map('TNotebook.Tab',background=[('selected','white'),('!selected','#dfe6ef')],foreground=[('selected',BLUE)])
        style.configure('TProgressbar',background=BLUE)
        for name in ('TEntry','TCombobox'):
            style.configure(name,padding=6,fieldbackground='white')

    def heading(self,parent,title):
        ttk.Label(parent,text=title,font=self.bold).pack(anchor='w')

    @staticmethod
    def button(parent,title,action,primary=False):
        btn=ttk.Button(parent,text=title,command=action,style='Primary.TButton' if primary else 'TButton')
        btn.pack(side='left',padx=(0,8))
        return btn

    def scan(self):
        names=list(adapters())
        self.devices.configure(values=names)
        if not names:
            self.result.set('No adapter detected. Connect a USB serial adapter and click Refresh.')
        elif self.device.get() not in names:
            self.result.set('Choose a detected adapter from the list or enter a device name.')
        else:
            self.result.set('Serial adapter detected. Check the speed before connecting.')

    def save_config(self):
        try:
            cfg=Settings(self.device.get().strip(),int(self.baud.get()),int(self.port.get()))
            cfg.save()
        except (ValueError,OSError) as exc:
            self.result.set('Check settings: '+str(exc))
            return False
        self.bridge.settings=cfg
        self.result.set('Serial settings saved.')
        return True

    def install_bridge(self):
        self.bridge.binary=ensure_tcpser(interactive=False)
        return 'tcpser is ready.'

    def start_bridge(self):
        if self.save_config():
            self.job('Starting',self.launch)

    def launch(self):
        self.install_bridge()
        self.bridge.start()
        return 'Bridge started. Test with AT on the Macintosh.'

    def stop_bridge(self):
        self.bridge.stop()
        return 'Bridge stopped. The serial port is available.'

    def restart_bridge(self):
        self.bridge.restart()
        return 'Bridge restarted.'

    def choose(self):
        path=filedialog.askopenfilename(parent=self.root,title='Choose a Macintosh file',
            filetypes=[('Text and MacBinary','*.txt *.md *.csv *.bin *.macbin'),('All files','*')])
        if not path:
            return
        self.bar['value']=0
        self.data=None
        try:
            kind,self.data=prepare(path)
            self.file_info.set(f'{Path(path).name}   /   {kind}\nOriginal size in bytes: {len(self.data)}')
            self.result.set('Check that the Macintosh has enough disk space before sending.')
        except (ValueError,OSError) as exc:
            self.file_info.set('No file selected')
            self.result.set(str(exc))
        self.sync()

    def send_file(self):
        if self.save_config():
            self.cancel.clear()
            self.bar['value']=0
            self.job('Sending',self.transfer)

    def transfer(self):
        with serial_port(self.bridge.settings) as port:
            self.events.put(('info','Waiting for the Macintosh to request the file…'))
            transmit(port,self.data,lambda n:self.events.put(('progress',n)),stop=self.cancel)
        return 'Macintosh confirmed receipt.'

    def receive_as(self):
        mode=list(FORMATS)[self.format.current()]
        path=filedialog.asksaveasfilename(parent=self.root,title='Choose a new destination',
              defaultextension={'archive':'.bin','text':'.txt','data':''}[mode])
        if not path:
            return
        if Path(path).exists():
            self.result.set('Choose a new name. Existing files are never replaced.')
            return
        if self.save_config():
            self.cancel.clear()
            self.in_bar['value']=0
            def incoming():
                self.events.put(('info','Waiting for File > Send File on the Macintosh…'))
                return receive_file(self.bridge.settings,path,mode,
                    lambda n,total:self.events.put(('incoming',(n,total))),self.cancel)
            self.job('Receiving',incoming)

    def job(self,name,action):
        if self.busy:
            return
        self.busy=name
        self.result.set(name+'…')
        self.sync()
        def worker():
            try:
                message=action()
            except Exception as exc:
                message=f'{name}: {exc}'
            self.events.put(('done',message))
        Thread(target=worker,daemon=True).start()

    def poll(self):
        while not self.events.empty():
            event,msg=self.events.get_nowait()
            if event=='incoming':
                n,total=msg
                self.in_bar['value']=100*n/total
                self.result.set(f'Received {n} / {total} archive bytes')
            elif event=='progress':
                self.bar['value']=100*msg/len(self.data)
                self.result.set(f'{msg} / {len(self.data)} bytes acknowledged')
            else:
                if event=='done':
                    self.busy=None
                    self.sync()
                self.result.set(msg)
        if not self.busy and self.last_state!=self.bridge.status():
            self.sync()
            self.result.set('Bridge exited. Check Diagnostics for details.')
        self.poll_id=self.root.after(100,self.poll)

    def sync(self):
        active=self.bridge.running
        self.last_state=self.bridge.status()
        self.status.set(self.busy+'…' if self.busy else self.last_state)
        self.engine.set(f'tcpser: {self.bridge.binary}' if self.bridge.binary else 'tcpser not found. Starting the bridge will install it automatically.')
        for w in self.inputs+[self.start,self.pick,self.send,self.install,self.format,self.receive]:
            w.state(['disabled' if active or self.busy else '!disabled'])
        if not self.data:
            self.send.state(['disabled'])
        if self.bridge.binary:
            self.install.state(['disabled'])
        for w in (self.stop,self.restart):
            w.state(['!disabled' if active and not self.busy else 'disabled'])
        self.abort_receive.state(['!disabled' if self.busy=='Receiving' else 'disabled'])
        self.abort.state(['!disabled' if self.busy=='Sending' else 'disabled'])

    def diagnostics(self):
        text=self.busy+'…' if self.busy else self.bridge.diagnostics()
        self.log.configure(state='normal')
        self.log.delete('1.0','end')
        self.log.insert('end',f'{self.status.get()}\n{self.engine.get()}\n{self.result.get()}\n\n{text}')
        self.log.configure(state='disabled')

    def close(self):
        if self.busy:
            if self.busy in ('Sending','Receiving'):
                self.cancel.set()
            self.result.set('Please wait for the current operation to finish before closing.')
            return
        if self.bridge.running and not messagebox.askyesno('Stop bridge?', 'Closing ends any active call. Stop the bridge and quit?',parent=self.root):
            return
        self.root.after_cancel(self.poll_id)
        self.bridge.close()
        self.root.destroy()


def launch():
    root=tk.Tk()
    Desktop(root)
    root.mainloop()
