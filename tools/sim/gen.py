import glob
s=sorted(glob.glob('../../lvgl/src/**/*.c',recursive=True)); W=sorted(glob.glob('../../main/webp/src/*/*.c')); f=sorted(glob.glob('../../main/fonts/*.c')); u=sorted(glob.glob('../../main/ui/*.c'))+sorted(glob.glob('../../main/media/*.c'))+sorted(glob.glob('../../main/weather/*.c'))+sorted(glob.glob('../../main/files/*.c'))+sorted(glob.glob('../../main/robo/*.c'))+sorted(glob.glob('../../main/agents/*.c'))+sorted(glob.glob('../../main/apps/store.c'))+sorted(glob.glob('../../main/apps/pack.c'))+sorted(glob.glob('../../main/remote/*.c'))+sorted(glob.glob('../../main/share/*.c'))+sorted(glob.glob('../../main/video/*.c'))+sorted(glob.glob('../../main/pics/*.c'))+W+['miniz_tinfl.c','sim_video.c','sim_share.c','sim_robo.c','sim_agents.c','sim_remote.c','sim.c','sim_music.c','sim_weather.c','sim_games.c','sim_files.c','sim_store.c','../../main/games/games.c']
o=open('build.ninja','w')
o.write('''inc = -I../../main/fast -DLV_CONF_INCLUDE_SIMPLE -I. -I../../lvgl -I../../main/webp
rule cc
  command = gcc $fl $inc -MMD -MF $out.d -c $in -o $out
  depfile = $out.d
  deps = gcc
rule ld
  command = gcc $san @$out.rsp -lm -o $out
  rspfile = $out.rsp
  rspfile_content = $in
rule art
  command = cd ../../main/art && ld -r -b binary -o ../../tools/sim/obj/art.o *.jpg *.png *.bin
''')
objs=[]
for i,x in enumerate(s+f+u):
    n=f'obj/{i}_{x.split("/")[-1]}.o'; own=x in u
    o.write(f'build {n}: cc {x}\n  fl = '+('-O1 -g -Wall -Wno-unused-function -fsanitize=address,undefined' if own and x not in W else '-O2 -w -U__SSE2__ -U__AVX2__' if x in W else '-O2 -w')+'\n'); objs.append(n)
o.write('build obj/art.o: art '+' '.join(sorted(glob.glob('../../main/art/*.*')))+'\n')
o.write('build sim: ld '+' '.join(objs+['obj/art.o'])+'\n  san = -fsanitize=address,undefined\n')
