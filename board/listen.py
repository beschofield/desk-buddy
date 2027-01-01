# listen.py PORT SECONDS [restart]: show the board's messages. Needs pyserial, which ESP-IDF includes.
import serial,sys,time
port,secs=sys.argv[1],float(sys.argv[2])
end=time.time()+secs;s=None
while time.time()<end:
    try:
        if s is None:
            s=serial.Serial();s.port=port;s.timeout=.3;s.dtr=False;s.rts=False;s.open()
            if len(sys.argv)>3:  # restart it, to see the first messages
                s.rts=True;time.sleep(.1);s.rts=False;sys.argv.pop()
        l=s.readline()
        if l:print(time.strftime('%H:%M:%S'),l.decode('utf8','replace').rstrip(),flush=True)
    except (serial.SerialException,OSError) as e:
        print('(reconnecting)',e,flush=True);s=None;time.sleep(.4)
