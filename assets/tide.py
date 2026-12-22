"""Render Tide, the optional 8-second LiteWall sample. Requires NumPy and FFmpeg."""
import numpy as np
import subprocess
from pathlib import Path
here = Path(__file__).resolve().parent
x = np.linspace(0,1,1920,dtype=np.float32)[None,:]
y = np.linspace(0,1,1080,dtype=np.float32)[:,None]
def rgb(*v):
    return np.array(v,dtype=np.float32)
def frame(t):
    sky = rgb(5,8,30) + (np.exp(-((x-.72)**2*6+(y-.5)**2*8))[:,:,None])*rgb(27,42,88)
    for i, (edge,base) in enumerate([
        ((131,106,255),(33,22,96)),((73,105,255),(11,28,95)),
        ((81,253,241),(8,79,156)),((35,149,247),(12,25,94)),
        ((132,79,255),(20,13,59)),((37,65,150),(4,9,32))]):
        a = i*.71
        h = .52+.069*i-.245*x+.133*np.sin(6*x+a+.52*np.sin(t+a))+.04*np.cos(9*x-t-a)+.025*np.sin(t+a)
        d = y-h
        depth = np.maximum(0,d)
        bright = .69+.31*np.sin(5*x-t+a)
        band = rgb(*base) + (rgb(*edge)-rgb(*base))*(bright*np.exp(-depth*14))[:,:,None]
        band += (bright*np.exp(-depth*220))[:,:,None]*rgb(48,68,76)
        sky += (np.exp(-np.abs(d)*26)*bright)[:,:,None]*rgb(6,12,24)
        sky += (band-sky)*np.clip(d*1080+.5,0,1)[:,:,None]
    return np.clip(sky,0,255).astype(np.uint8)
if __name__ == '__main__':
    command=['ffmpeg','-n','-v','error','-f','rawvideo','-pix_fmt','rgb24','-s','1920x1080','-r','30','-i','-','-an','-c:v','libx264','-preset','veryfast','-threads','4','-crf','16','-pix_fmt','yuv420p','-movflags','+faststart',str(here/'Tide.mp4')]
    with subprocess.Popen(command,stdin=subprocess.PIPE) as proc:
        for i in range(240):
            proc.stdin.write(frame(i*2*np.pi/240).tobytes())
    if proc.returncode:
        raise SystemExit(proc.returncode)
