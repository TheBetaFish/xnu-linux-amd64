# SPDX-License-Identifier: GPL-2.0-only
from wire import Adapter
class Desktop(Adapter):
    def action(self):
        d=self.display
        def click(x,y,tx=None,ty=None):
            d.button(1,True,x,y)
            if tx!=None:
                d.move(tx,ty)
                x,y=tx,ty
            d.button(1,False,x,y)
        if self.stage==0:
            self.capture('windows')
            d.type_text('id\r')
        elif self.stage==1:
            self.capture('shell')
            click(507,105,459,73)
        elif self.stage==2:
            self.capture('raised')
            d.type_text('motd\r')
        elif self.stage==3:
            self.capture('opened')
            click(61,60)
        elif self.stage==4:
            self.capture('refocus')
            d.type_text('pwd\r')
        elif self.stage==5:
            self.capture('directory')
            d.type_text('exit\r')
        elif self.stage==6:
            self.capture('remaining')
            d.type_text('\rq\r')
        else:
            raise RuntimeError('desktop did not exit')
        self.log(input_stage=self.stage)
        self.stage+=1
        self.idle=0
    def exchange(self,line):
        super().exchange(line)
        if self.display and line==b'@P' and self.tiles>10 and self.idle>8:
            self.action()
