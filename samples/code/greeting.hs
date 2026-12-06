-- A small Haskell sample for trying out the colors.
module Main where

import Data.Char (toUpper)
import qualified Data.Map as Map

{- Counts the greetings it has given. -}
data Greeter = Greeter
  { name  :: String
  , count :: Int
  } deriving (Show)

greet :: Bool -> Greeter -> (String, Greeter)
greet loud g = (if loud then map toUpper text else text, g')
  where
    g'   = g { count = count g + 1 }
    text = "Hello, " ++ name g ++ "! (greeting number " ++ show (count g') ++ ")"

main :: IO ()
main = do
  let greeter = Greeter "Haiku" 0
      (text, _) = greet True greeter
      table = Map.fromList [(1 :: Int, "one"), (2, "two")]
  putStrLn text
  print (Map.lookup 3 table, 0x1F, 2.5e-3)
