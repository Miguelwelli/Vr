// node tools/musica/gerar.cjs. O resultado já vem no ZIP e dispensa Node no build Android.
const fs=require("fs"), path=require("path");
const babel=require("@babel/core");
const root=path.resolve(__dirname,"../../app/src/main/assets/lume-musica");
const result=babel.transformFileSync(path.join(__dirname,"player.js"),{
  presets:[[require("@babel/preset-env"),{targets:{chrome:"37"},modules:false,loose:true}]],
  sourceType:"script",babelrc:false,configFile:false,comments:true
});
require('acorn').parse(result.code,{ecmaVersion:5});
fs.writeFileSync(path.join(root,"app.js"),"// Gerado de tools/musica/player.js. Edite o original.\n"+result.code+"\n");
